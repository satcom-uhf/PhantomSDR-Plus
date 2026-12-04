#include <complex>

#include "fft.h"
#include "signal.h"
#include "utils/dsp.h"
#include "kiwi_bridge.h"

#include <atomic>
#include <cctype>
#include <chrono>
#include <thread>
#include <mutex>
#include <iostream>
#include <unordered_map>
#include <cmath>
#include <curl/curl.h>
#include <nlohmann/json.hpp>

std::atomic<bool> g_public_iq_enabled{true};
std::atomic<int> g_iq_wide_max_scale{1};
std::atomic<int> g_iq_wide_limit{4};
std::atomic<int> g_iq_wide_active{0};

// ---- Synchronous AM (SAM) product detector with simple PI-PLL ----
namespace {
struct SAM_PLL {
    double fs = 48000.0;
    double theta = 0.0;     // NCO phase
    double dtheta = 0.0;    // nominal freq offset (rad/sample), keep at 0 for centered carrier
    double ki = 0.0, kp = 0.0;
    double acc = 0.0;       // integrator

    // Separate DC blocker state for each channel
    float xm1_L = 0.0f, ym1_L = 0.0f;       // Left channel
    float xm1_R = 0.0f, ym1_R = 0.0f;       // Right channel
    float xm1_mono = 0.0f, ym1_mono = 0.0f; // Mono (legacy SAM)

    double dc_a_mono   = 0.999; // Gentler for natural bass
    double dc_a_stereo = 0.999; // Even gentler for stereo imaging
    double dc_a        = 0.997; // Current active coefficient

    // Signal magnitude tracking for normalization
    float mag_avg   = 1.0f;
    float mag_alpha = 0.01f; // Responsive tracking

    // Lock detector.  When the PLL is locked, the normalized in-phase carrier
    // component (Ir) sits near +1 and the quadrature (Qr) near 0; unlocked, Ir
    // wanders and its average collapses toward 0.  lock_ema is a slow average of
    // Ir (~40 ms); `locked` is the hysteresis'd boolean the UI reads.
    float lock_ema = 0.0f;
    bool  locked   = false;

    // Recompute the PI loop gains for a given loop bandwidth WITHOUT resetting
    // the NCO/integrator state.  Lets us switch loop bandwidth per mode (narrow
    // for mono SAM, wider for C-QUAM) without dropping lock.
    inline void set_loop_bw(double loop_bw_hz) {
        // Convert loop bandwidth to discrete PI gains (damping factor 0.707)
        const double damping = 0.707;
        const double wn = 2.0 * M_PI * loop_bw_hz / fs;
        kp = 2.0 * damping * wn;
        ki = wn * wn;
    }

    void setup(double sample_rate, double loop_bw_hz = 50.0) {
        fs = sample_rate > 1.0 ? sample_rate : 48000.0;
        set_loop_bw(loop_bw_hz);
        setup_cquam_b();
        reset_cquam_b();
        // Reset state
        theta = 0.0;
        acc = 0.0;
        xm1_L = xm1_R = xm1_mono = 0.0f;
        ym1_L = ym1_R = ym1_mono = 0.0f;
        mag_avg = 1.0f;
        lock_ema = 0.0f;
        locked = false;
    }

    // Read-outs for the UI next to the AM/SAM button.  In lock the phase error
    // is ~0, so the NCO step is just the integrator: acc rad/sample is the
    // carrier's distance from the dial, + = carrier above.  quality() is the
    // lock detector's average, 1.0 = fully locked (yellow at 0.85).
    inline float offset_hz() const { return (float)(acc * fs / (2.0 * M_PI)); }
    inline float quality()   const { return lock_ema; }

    // FIX: wrap() was defined here but never called — step() and step_cquam()
    // both do inline phase wrapping with if-statements.  The dead function
    // produced a -Wunused-function warning and has been removed.

    // Set stereo mode (switches DC blocker coefficient)
    inline void set_stereo_mode(bool stereo) {
        dc_a = stereo ? dc_a_stereo : dc_a_mono;
    }

    // Separate DC blocking functions for each channel
    inline float dcblock_L(float x) {
        float y = x - xm1_L + (float)dc_a * ym1_L;
        xm1_L = x;
        ym1_L = y;
        return y;
    }

    inline float dcblock_R(float x) {
        float y = x - xm1_R + (float)dc_a * ym1_R;
        xm1_R = x;
        ym1_R = y;
        return y;
    }

    inline float dcblock_mono(float x) {
        float y = x - xm1_mono + (float)dc_a * ym1_mono;
        xm1_mono = x;
        ym1_mono = y;
        return y;
    }

    // Mono SAM product detector.
    //
    // The PLL locks on the CARRIER phasor (Ic,Qc) — the baseband low-pass
    // filtered to <500 Hz, i.e. essentially the pure carrier — which is far more
    // stable than locking on carrier+sidebands: on deep modulation the full
    // signal's in-phase term can swing negative and make atan2 jump by π,
    // slipping the loop.  The carrier-locked phase then demodulates the FULL
    // signal (Isig,Qsig) to produce the audio.
    inline float step(float Ic, float Qc, float Isig, float Qsig) {
        // Track carrier magnitude for phase-detector normalization (keeps loop
        // gain independent of signal strength).
        float mag = sqrtf(Ic * Ic + Qc * Qc);
        if (mag > 0.0001f) {
            mag_avg = mag_avg * (1.0f - mag_alpha) + mag * mag_alpha;
        }
        float norm_factor = (mag_avg > 0.0001f) ? (1.0f / mag_avg) : 1.0f;
        float In = Ic * norm_factor;
        float Qn = Qc * norm_factor;

        // NCO rotation by -theta to bring the carrier to baseband.
        float c = cosf((float)theta);
        float s = sinf((float)theta);
        float Ir =  In * c + Qn * s;
        float Qr = -In * s + Qn * c;

        // Phase detector — atan2 for robust acquisition over wide range.
        float e = atan2f(Qr, Ir);

        // PI loop filter with anti-windup clamp on the integrator (prevents
        // wind-up and sudden phase jumps / stuttering on off-frequency signals).
        acc += ki * e;
        const double max_acc = M_PI / 4.0;
        if (acc >  max_acc) acc =  max_acc;
        if (acc < -max_acc) acc = -max_acc;
        double u = kp * e + acc;

        // Advance NCO and wrap phase to [-π, π].
        theta += dtheta + u;
        if (theta >  M_PI) theta -= 2.0 * M_PI;
        if (theta <= -M_PI) theta += 2.0 * M_PI;

        // Lock detector: slow-average the normalized in-phase carrier (≈1 when
        // locked, →0 when not), then apply hysteresis for a steady indicator.
        // Use cos(phase error) = Ir / |phasor|, which is amplitude-INDEPENDENT
        // (robust to AM modulation depth): ~1 when phase-locked, ~0 when the loop
        // is slipping.  Averaging raw Ir instead sagged below threshold on deeply
        // modulated carriers, so lock was never indicated even when locked.
        float phasor = sqrtf(Ir * Ir + Qr * Qr) + 1e-6f;
        float cos_e  = Ir / phasor;
        lock_ema += 0.002f * (cos_e - lock_ema);
        if (lock_ema >= 0.85f) locked = true;
        else if (lock_ema <= 0.60f) locked = false;

        // Demodulate the FULL signal (carrier+sidebands) with the carrier-locked
        // phase.  Reusing the same c,s as the phase detector makes the output the
        // in-phase component of the raw baseband — identical amplitude to the
        // previous full-signal detector, so AM loudness / AGC calibration is
        // unchanged; only the lock is more robust.
        float sigIr = Isig * c + Qsig * s;
        return dcblock_mono(sigIr);
    }

    // C-QUAM stereo decoder with separate DC blockers
    void step_cquam(float I, float Q, float &outL, float &outR) {
        // Track signal magnitude for normalization
        float mag = sqrtf(I * I + Q * Q);
        if (mag > 0.0001f) {
            mag_avg = mag_avg * (1.0f - mag_alpha) + mag * mag_alpha;
        }

        // Normalize inputs
        float invmag = (mag_avg > 0.0001f) ? 1.0f / mag_avg : 1.0f;
        float In = I * invmag;
        float Qn = Q * invmag;

        // Rotate into PLL tracking frame
        float c = cosf((float)theta);
        float s = sinf((float)theta);
        float Ir =  In * c + Qn * s;
        float Qr = -In * s + Qn * c;

        // Phase detector: atan2 for robust lock
        float e = atan2f(Qr, Ir);

        // PI loop filter with anti-windup
        acc += ki * e;
        // Clamp integrator to prevent wind-up and sudden phase jumps (stuttering)
        const double max_acc = M_PI / 4.0;
        if (acc >  max_acc) acc =  max_acc;
        if (acc < -max_acc) acc = -max_acc;
        double u = kp * e + acc;

        // Advance NCO and wrap phase
        theta += dtheta + u;
        if (theta >  M_PI) theta -= 2.0 * M_PI;
        if (theta <= -M_PI) theta += 2.0 * M_PI;

        // In C-QUAM, Ir ~ (L+R), Qr ~ (L-R) after proper normalization.
        float sum  = Ir * mag_avg;
        float diff = -Qr * mag_avg; // INVERTED: Fixes rapid gain changes / pumping effect.
                                    // The quadrature demodulator output (L-R) had opposite
                                    // polarity, causing L and R to fight each other → volume
                                    // fluctuations. Inverting restores correct phase relationship.

        // ---- Decoder B: textbook C-QUAM, and the blend ----------------------
        // Decoder A above (wide 50 Hz atan2 loop, Ir / -Qr) is robust on a
        // fading carrier, but its loop follows -- and cancels -- the bass L-R,
        // and it skips the C-QUAM corrections.  B is what a real C-QUAM decoder
        // does: L+R = envelope, L-R = E·tanφ = E·Qr/Ir, and once locked a narrow
        // 4 Hz loop driven by the decoded L-R (zero-mean, so no lock bias).
        // Synthetic, 40 % mod: A 27 dB separation at 1 kHz / 7 dB at 100 Hz /
        // -28 dB THD; B 50 / 30 dB / -61 dB.  But on a fading carrier (1350 kHz
        // skywave, 2026-11-25) B's narrow loop lets the phase wander through as
        // loud L-R rumble.  So both run, and the output crossfades to A while
        // B's loop frequency jitters (fading: 6-16 Hz rms; steady carrier:
        // 0.04 Hz; legit 40 Hz bass stereo: <= 0.15 Hz).
        {
            const float cs = cosf((float)thetaB);
            const float sn = sinf((float)thetaB);
            const float IrB =  In * cs + Qn * sn;
            const float QrB = -In * sn + Qn * cs;
            const float env = sqrtf(IrB * IrB + QrB * QrB) + 1e-9f;
            // cosφ floored at 0.2 (|φ| <= 78°): beyond it is overmodulation or
            // noise and 1/cosφ would blow up.  0.3 clipped real modulation: at
            // 80 % one-channel mod it held separation to 35 dB / THD -29 dB;
            // 0.2 gives 48 dB / -58 dB, the same elsewhere (0.1 adds noise).
            const float Ic = std::max(IrB, 0.2f * env);
            const float tdiff = QrB / Ic * env;          // decoded L-R, normalized

            // Lock detector, own thresholds: stereo modulation lowers the mean
            // cosφ, so mono SAM's 0.85 is never reached on deep modulation.
            const bool was_locked = cq_locked;
            cq_lock_ema += 0.002f * (IrB / env - cq_lock_ema);
            if (cq_lock_ema >= 0.60f) cq_locked = true;
            else if (cq_lock_ema <= 0.35f) cq_locked = false;
            // After lock the narrow loop still pulls in the carrier offset for
            // ~0.2 s; seeding the jitter meter at the lock instant read that
            // as 1.6 Hz of "fading" and held A for 4-7 s.  So the meter just
            // follows the loop for 0.3 s and measures from then on.
            if (cq_locked && !was_locked) cq_settle = (int)(0.3 * fs);
            if (!cq_locked) cq_settle = 0;

            float eB;
            double g_kp, g_ki;
            if (cq_locked) {
                eB = std::clamp(tdiff, -1.0f, 1.0f);
                g_kp = cq_kp; g_ki = cq_ki;
            } else {
                eB = atan2f(QrB, IrB);                   // acquire like A
                g_kp = kp; g_ki = ki;
            }
            accB += g_ki * eB;
            if (accB >  max_acc) accB =  max_acc;
            if (accB < -max_acc) accB = -max_acc;
            thetaB += dtheta + g_kp * eB + accB;
            if (thetaB >  M_PI) thetaB -= 2.0 * M_PI;
            if (thetaB <= -M_PI) thetaB += 2.0 * M_PI;

            // Carrier-stability meter: rms wander of B's loop frequency around
            // its 1 s average, in Hz.
            const float fB = (float)(accB * fs / (2.0 * M_PI));
            if (cq_settle > 0) {
                cq_settle--;
                cq_f_slow = fB;
                cq_jit = 0.0f;
            } else {
                cq_f_slow += cq_a_slow * (fB - cq_f_slow);
                const float dev = fB - cq_f_slow;
                cq_jit += cq_a_jit * (dev * dev - cq_jit);
            }
            const float jit_hz = sqrtf(std::max(cq_jit, 0.0f));

            // Weight of A: 0 below 0.25 Hz rms, 1 above 0.6 Hz.  Goes to A in
            // ~50 ms, back to B over ~1 s; A whenever B is not locked.
            float tgt = (cq_locked && cq_settle == 0)
                ? std::clamp((jit_hz - 0.25f) / (0.60f - 0.25f), 0.0f, 1.0f)
                : 1.0f;
            cq_wA += (tgt > cq_wA ? cq_a_fast : cq_a_rel) * (tgt - cq_wA);

            const float sumB  = env * mag_avg;
            const float diffB = -tdiff * mag_avg;        // same sign as A
            sum  = cq_wA * sum  + (1.0f - cq_wA) * sumB;
            diff = cq_wA * diff + (1.0f - cq_wA) * diffB;
        }

        // ---- Stereo amount from the 25 Hz pilot, and the pilot notch -------
        // A real C-QUAM receiver plays stereo only while the pilot is there.
        // Without that, AM-S on an ordinary AM station turned the quadrature
        // noise and transmitter phase distortion into fake stereo (864 kHz:
        // L-R as loud as L+R below 100 Hz).  Pilot SNR = power in a ~1 Hz
        // band at 25 Hz of L-R against the same at 20 and 30 Hz.  Measured
        // 2026-11-25: 1350 kHz steady 27 dB, 1350 kHz while fading 0-3 dB,
        // mono stations 729/864 kHz -4..+3 dB.  Stereo amount: 0 at <= 6 dB,
        // 1 at >= 15 dB; towards mono in ~0.2 s, back to stereo over ~1 s.
        {
            const std::complex<float> x(diff, 0.0f);
            auto lp2 = [this](std::complex<float> &s1, std::complex<float> &s2,
                              std::complex<float> v) {
                s1 += cq_a_pil * (v - s1);
                s2 += cq_a_pil * (s1 - s2);
                return s2;
            };
            const std::complex<float> yp = lp2(cq_p1[0], cq_p2[0], x * std::conj(cq_rot[0]));
            const std::complex<float> y20 = lp2(cq_p1[1], cq_p2[1], x * std::conj(cq_rot[1]));
            const std::complex<float> y30 = lp2(cq_p1[2], cq_p2[2], x * std::conj(cq_rot[2]));
            const std::complex<float> ym  = lp2(cq_m1, cq_m2, std::complex<float>(sum, 0.0f) * std::conj(cq_rot[0]));
            for (int k = 0; k < 3; k++) cq_rot[k] *= cq_step[k];
            if (++cq_rot_n >= 4096) {          // keep the phasors on the unit circle
                cq_rot_n = 0;
                for (auto &r : cq_rot) r /= std::abs(r);
            }
            cq_pw_p += cq_a_pw * (std::norm(yp) - cq_pw_p);
            cq_pw_n += cq_a_pw * (0.5f * (std::norm(y20) + std::norm(y30)) - cq_pw_n);
            cq_pw_m += cq_a_pw * (std::norm(ym) - cq_pw_m);
            const float psnr = 10.0f * log10f((cq_pw_p + 1e-12f) / (cq_pw_n + 1e-12f));
            // Purity: a C-QUAM pilot is phase-only, so it sits in L-R and not
            // in L+R (1350 kHz: +24..26 dB).  Two co-channel carriers ~25 Hz
            // apart beat in amplitude AND phase, so the tone is as strong in
            // L+R (1440 kHz at night: -3.7 dB) -- that made false stereo from
            // the other station's audio, and the peak AGC 9 dB quieter.
            const float pur  = 10.0f * log10f((cq_pw_p + 1e-12f) / (cq_pw_m + 1e-12f));
            // Credibility, only where the pilot is marginal (SNR < ~22 dB;
            // clean C-QUAM reads ~27): broadcast L and R are correlated, so
            // L-R stays under L+R (1350 kHz: -4..-14 dB over 100-4000 Hz).
            // Co-channel audio or noise in L-R brings it to 0 dB or above
            // (1440 kHz at night: -0.1..+8 dB).  A strong pilot skips this, so
            // one-channel passages on a clean station stay in stereo.
            auto hp = [this](float v, float &z1, float &z2) {
                const float y = cq_hb0 * v + z1;
                z1 = cq_hb1 * v - cq_ha1 * y + z2;
                z2 = cq_hb0 * v - cq_ha2 * y;   // b2 == b0 for a high-pass
                return y;
            };
            const float dh = hp(diff, cq_hd1, cq_hd2);
            const float sh = hp(sum,  cq_hs1, cq_hs2);
            cq_pw_dh += cq_a_cred * (dh * dh - cq_pw_dh);
            cq_pw_sh += cq_a_cred * (sh * sh - cq_pw_sh);
            const float smr  = 10.0f * log10f((cq_pw_dh + 1e-15f) / (cq_pw_sh + 1e-15f));
            const float cred = std::max(std::clamp((psnr - 18.0f) / (24.0f - 18.0f), 0.0f, 1.0f),
                                        std::clamp((-0.5f - smr) / (-0.5f + 3.0f), 0.0f, 1.0f));
            const float tgt = std::min({std::clamp((psnr - 6.0f) / (15.0f - 6.0f), 0.0f, 1.0f),
                                        std::clamp((pur  - 3.0f) / (10.0f - 3.0f), 0.0f, 1.0f),
                                        cred});
            cq_k += (tgt < cq_k ? cq_a_kdown : cq_a_kup) * (tgt - cq_k);
            cq_pilot = cq_k >= 0.5f;

            // Same 25 Hz notch on L+R and L-R: equal phase in both, so the
            // notch costs no separation (on L-R alone it cost 6 dB).  Two Q 2
            // stages: the 1350 kHz pilot reads 24.80 Hz here, where a single
            // Q 4 notch took off only 17 dB; the pair gives ~-60 dB over
            // 24.7-25.3 Hz and costs ~2 dB at 40 Hz (the page high-passes at 60).
            auto notch = [this](float v, float &z1, float &z2) {
                const float y = cq_nb0 * v + z1;
                z1 = cq_nb1 * v - cq_na1 * y + z2;
                z2 = cq_nb0 * v - cq_na2 * y;   // b2 == b0 for a notch
                return y;
            };
            diff = notch(notch(cq_k * diff, cq_nd1, cq_nd2), cq_nd3, cq_nd4);
            sum  = notch(notch(sum, cq_ns1, cq_ns2), cq_ns3, cq_ns4);
        }

        float L = 0.5f * (sum + diff);
        float R = 0.5f * (sum - diff);

        // Use separate DC blockers for each channel
        outL = dcblock_L(L);
        outR = dcblock_R(R);
    }

    // C-QUAM decoder B + blend state (see step_cquam).
    double thetaB = 0.0, accB = 0.0;
    double cq_kp = 0.0, cq_ki = 0.0;       // 4 Hz tracking loop
    float  cq_lock_ema = 0.0f;
    bool   cq_locked   = false;
    int    cq_settle   = 0;
    float  cq_f_slow = 0.0f, cq_jit = 0.0f;
    float  cq_wA = 1.0f;                   // start on the robust decoder
    float  cq_a_slow = 0.0f, cq_a_jit = 0.0f, cq_a_fast = 0.0f, cq_a_rel = 0.0f;

    // Pilot detector / stereo amount / notch state (see step_cquam).
    std::complex<float> cq_rot[3]  = {1.0f, 1.0f, 1.0f};   // 25, 20, 30 Hz
    std::complex<float> cq_step[3] = {1.0f, 1.0f, 1.0f};
    std::complex<float> cq_p1[3] = {}, cq_p2[3] = {};
    std::complex<float> cq_m1 = 0.0f, cq_m2 = 0.0f;           // 25 Hz in L+R
    float  cq_pw_m = 0.0f;
    float  cq_hb0 = 1.0f, cq_hb1 = 0.0f, cq_ha1 = 0.0f, cq_ha2 = 0.0f;   // 100 Hz HP
    float  cq_hd1 = 0.0f, cq_hd2 = 0.0f, cq_hs1 = 0.0f, cq_hs2 = 0.0f;
    float  cq_pw_dh = 0.0f, cq_pw_sh = 0.0f, cq_a_cred = 0.0f;
    int    cq_rot_n = 0;
    float  cq_pw_p = 0.0f, cq_pw_n = 0.0f;
    float  cq_k = 0.0f;                    // stereo amount, starts mono
    bool   cq_pilot = false;               // reported to the page (QUAM button)
    float  cq_a_pil = 0.0f, cq_a_pw = 0.0f, cq_a_kdown = 0.0f, cq_a_kup = 0.0f;
    float  cq_nb0 = 1.0f, cq_nb1 = 0.0f, cq_na1 = 0.0f, cq_na2 = 0.0f;
    float  cq_nd1 = 0.0f, cq_nd2 = 0.0f, cq_ns1 = 0.0f, cq_ns2 = 0.0f;
    float  cq_nd3 = 0.0f, cq_nd4 = 0.0f, cq_ns3 = 0.0f, cq_ns4 = 0.0f;

    inline void setup_cquam_b() {
        const double wn = 2.0 * M_PI * 4.0 / fs;
        cq_kp = 2.0 * 0.707 * wn;
        cq_ki = wn * wn;
        cq_a_slow = (float)(1.0 / (1.0  * fs));
        cq_a_jit  = (float)(1.0 / (0.5  * fs));
        cq_a_fast = (float)(1.0 / (0.05 * fs));
        cq_a_rel  = (float)(1.0 / (1.0  * fs));

        const double fpil[3] = {25.0, 20.0, 30.0};
        for (int k = 0; k < 3; k++) {
            const double w = 2.0 * M_PI * fpil[k] / fs;
            cq_step[k] = std::complex<float>((float)std::cos(w), (float)std::sin(w));
        }
        cq_a_pil   = (float)(1.0 - std::exp(-2.0 * M_PI * 1.0 / fs));  // 1 Hz, x2
        cq_a_pw    = (float)(1.0 / (1.0 * fs));
        cq_a_kdown = (float)(1.0 / (0.2 * fs));
        cq_a_kup   = (float)(1.0 / (1.0 * fs));

        // RBJ high-pass, 100 Hz, Q 0.707, for the credibility measure.
        {
            const double w1 = 2.0 * M_PI * 100.0 / fs;
            const double a1 = std::sin(w1) / (2.0 * 0.7071);
            const double n0 = 1.0 + a1, c1 = std::cos(w1);
            cq_hb0 = (float)((1.0 + c1) / 2.0 / n0);
            cq_hb1 = (float)(-(1.0 + c1) / n0);
            cq_ha1 = (float)(-2.0 * c1 / n0);
            cq_ha2 = (float)((1.0 - a1) / n0);
        }
        cq_a_cred = (float)(1.0 / (2.0 * fs));

        // RBJ notch, 25 Hz, Q 2 (used twice, see step_cquam).
        const double w0 = 2.0 * M_PI * 25.0 / fs;
        const double al = std::sin(w0) / (2.0 * 2.0);
        const double a0 = 1.0 + al;
        cq_nb0 = (float)(1.0 / a0);
        cq_nb1 = (float)(-2.0 * std::cos(w0) / a0);
        cq_na1 = cq_nb1;
        cq_na2 = (float)((1.0 - al) / a0);
    }

    inline void reset_cquam_b() {
        thetaB = 0.0; accB = 0.0;
        cq_lock_ema = 0.0f; cq_locked = false; cq_settle = 0;
        cq_f_slow = 0.0f; cq_jit = 0.0f;
        cq_wA = 1.0f;
        for (int k = 0; k < 3; k++) { cq_rot[k] = 1.0f; cq_p1[k] = cq_p2[k] = 0.0f; }
        cq_rot_n = 0;
        cq_pw_p = cq_pw_n = cq_pw_m = 0.0f;
        cq_m1 = cq_m2 = 0.0f;
        cq_hd1 = cq_hd2 = cq_hs1 = cq_hs2 = 0.0f;
        cq_pw_dh = cq_pw_sh = 0.0f;
        cq_k = 0.0f; cq_pilot = false;
        cq_nd1 = cq_nd2 = cq_ns1 = cq_ns2 = 0.0f;
        cq_nd3 = cq_nd4 = cq_ns3 = cq_ns4 = 0.0f;
    }

    void reset() {
        reset_cquam_b();
        theta = 0.0;
        acc = 0.0;
        xm1_L = xm1_R = xm1_mono = 0.0f;
        ym1_L = ym1_R = ym1_mono = 0.0f;
        mag_avg = 1.0f;
        lock_ema = 0.0f;
        locked = false;
    }
};

// Keep a per-AudioClient SAM_PLL instance without editing headers
static std::unordered_map<const void*, std::shared_ptr<SAM_PLL>> g_sam_by_client;
static std::mutex g_sam_mutex; // Thread-safe access to prevent crashes on rapid mode switching

// Helper to get/create SAM for a client pointer.
// Returns a shared_ptr so the PLL object survives concurrent cleanup_sam()
// calls — the caller holds a live reference even if the map entry is erased.
static std::shared_ptr<SAM_PLL> get_sam(const void* key, double fs) {
    std::lock_guard<std::mutex> lock(g_sam_mutex);
    auto it = g_sam_by_client.find(key);
    if (it == g_sam_by_client.end()) {
        auto sam = std::make_shared<SAM_PLL>();
        sam->setup(fs, 50.0);
        auto it2 = g_sam_by_client.emplace(key, sam);
        return it2.first->second;
    }
    // Refresh fs if changed (resets PLL state — acceptable, sample rate changes are rare)
    if (fabs(it->second->fs - fs) > 1.0) {
        it->second->setup(fs, 50.0);
    }
    return it->second;
}

// Cleanup SAM instance for a client
static void cleanup_sam(const void* key) {
    std::lock_guard<std::mutex> lock(g_sam_mutex);
    g_sam_by_client.erase(key);
}

} // namespace

// --- Aggressive time-domain impulse blanker on complex baseband ---
static void apply_impulse_blanker_complex(std::complex<float>* buf,
                                          int len,
                                          float threshold_mul = 3.0f,
                                          int blank_len = 32)
{
    if (!buf || len <= 0) {
        return;
    }

    // Compute RMS magnitude of the complex buffer
    double sum_sq = 0.0;
    for (int i = 0; i < len; ++i) {
        const float re = buf[i].real();
        const float im = buf[i].imag();
        sum_sq += static_cast<double>(re) * re +
                  static_cast<double>(im) * im;
    }

    // FIX: Removed redundant `|| len <= 0` — already checked and returned above.
    if (sum_sq <= 0.0) {
        return;
    }

    const float rms = std::sqrt(static_cast<float>(sum_sq / len));
    if (rms <= 0.0f) {
        return;
    }

    const float thr = threshold_mul * rms;

    int hold = 0;
    std::complex<float> last(0.0f, 0.0f);

    for (int i = 0; i < len; ++i) {
        const std::complex<float> s = buf[i];
        const float mag_sq = static_cast<float>(s.real() * s.real() +
                                                s.imag() * s.imag());

        if (hold > 0) {
            // Still blanking
            buf[i] = last;
            --hold;
        } else if (mag_sq > thr * thr) {
            // Start blanking
            buf[i] = last;
            hold = blank_len - 1;
        } else {
            // Normal sample
            last = s;
        }
    }
}

// ============================================================================
// GEO-LOCATION LOOKUP — async, one call per user connection
// Uses ip-api.com (free, no key, 45 req/min).  Private IPs are short-circuited
// locally and never sent to any external service.
// ============================================================================
namespace {

static size_t geo_write_cb(char *ptr, size_t size, size_t nmemb, void *ud) {
    static_cast<std::string *>(ud)->append(ptr, size * nmemb);
    return size * nmemb;
}

// Convert ISO 3166-1 alpha-2 code → flag emoji (UTF-8).
// Each regional-indicator letter is U+1F1E6..U+1F1FF.
static std::string country_flag(const std::string &cc) {
    if (cc.size() != 2) return "";
    auto encode4 = [](uint32_t cp) -> std::string {
        std::string s;
        s += char(0xF0 | (cp >> 18));
        s += char(0x80 | ((cp >> 12) & 0x3F));
        s += char(0x80 | ((cp >> 6)  & 0x3F));
        s += char(0x80 | ( cp        & 0x3F));
        return s;
    };
    return encode4(0x1F1E6u + uint32_t(std::toupper((unsigned char)cc[0]) - 'A'))
         + encode4(0x1F1E6u + uint32_t(std::toupper((unsigned char)cc[1]) - 'A'));
}

// strip_port() now lives in utils.cpp — the per-IP connection limiter in
// websocket.cpp needs the same address spelling this file records, so the two
// cannot be allowed to drift apart.

// Returns true if the IP is RFC-1918 / loopback / link-local — skip API call.
static bool is_private_ip(const std::string &ip_raw) {
    // ip_address is only port-stripped, so a dual-stack listener hands us the
    // IPv4-mapped spelling ("::ffff:127.0.0.1"). Unmap it first, or every
    // prefix test below misses and a LAN/loopback client gets sent to the geo
    // API — which answers nothing, leaving geo empty and the label as a bare IP.
    const std::string ip = normalize_client_ip(ip_raw);
    if (ip.empty() || ip == "127.0.0.1" || ip == "::1") return true;
    // IPv4 private ranges: 10.x, 172.16-31.x, 192.168.x
    if (ip.rfind("10.",      0) == 0) return true;
    if (ip.rfind("192.168.", 0) == 0) return true;
    if (ip.rfind("169.254.", 0) == 0) return true;
    if (ip.rfind("172.",     0) == 0) {
        const auto dot2 = ip.find('.', 4);
        if (dot2 != std::string::npos) {
            try {
                int second = std::stoi(ip.substr(4, dot2 - 4));
                if (second >= 16 && second <= 31) return true;
            } catch (...) {
                // Malformed octet — not a valid private range, continue
            }
        }
    }
    return false;
}

// Blocking geo lookup — always called from a detached background thread.
static std::string lookup_geo(const std::string &ip) {
    if (is_private_ip(ip)) return "Local";

    CURL *curl = curl_easy_init();
    if (!curl) return "";

    std::string response;
    const std::string url =
        "http://ip-api.com/json/" + ip +
        "?fields=status,city,country,countryCode";

    curl_easy_setopt(curl, CURLOPT_URL,            url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION,  geo_write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA,      &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT,        5L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 3L);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL,       1L);

    const CURLcode rc = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    if (rc != CURLE_OK || response.empty()) return "";

    try {
        auto j = nlohmann::json::parse(response);
        if (j.value("status", "") != "success") return "";

        const std::string city = j.value("city",        "");
        const std::string cc   = j.value("countryCode", "");
        const std::string flag = country_flag(cc);

        if (city.empty())
            return flag + " " + j.value("country", cc);
        return flag + " " + city + ", " + cc;
    } catch (...) {
        return "";
    }
}

} // namespace

// monitor_audio_thread_running is declared extern in signal.h;
// total_audio_bits_sent and audio_kbits_per_second are defined below.
std::atomic<bool> monitor_audio_thread_running{false};
std::atomic<size_t> total_audio_bits_sent{0};
std::atomic<double> audio_kbits_per_second{0.0};

void monitor_audio_data_rate() {
    monitor_audio_thread_running = true;
    while (monitor_audio_thread_running) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        size_t bits = total_audio_bits_sent.exchange(0);
        audio_kbits_per_second.store(bits / 1000.0, std::memory_order_relaxed);
    }
}

// Use call_once to eliminate the TOCTOU race where multiple audio threads
// could simultaneously observe !monitor_audio_thread_running and each spawn
// their own monitor thread, corrupting the kbits statistics.
static std::once_flag audio_monitor_once_flag;

void ensure_audio_monitor_thread_runs() {
    std::call_once(audio_monitor_once_flag, [] {
        std::thread(monitor_audio_data_rate).detach();
    });
}



AudioClient::AudioClient(connection_hdl hdl,
                         PacketSender &sender,
                         audio_compressor audio_compression,
                         bool is_real,
                         int audio_fft_size,
                         int audio_max_sps,
                         int fft_result_size)
    : Client(hdl, sender, AUDIO),
      is_real(is_real),
      audio_fft_size(audio_fft_size),
      fft_result_size(fft_result_size),
      audio_rate(audio_max_sps),
      signal_slices(sender.get_signal_slices()),
      signal_slice_mtx(sender.get_signal_slice_mtx()),
      // Look-ahead 15 ms (was 100, then 25 ms): every listener's audio is
      // delayed by exactly this much. The gain needs ~10 ms to come down
      // (3 ms fast branch in Auto, 2 ms attack in Fast/Medium/Slow); offline,
      // a sudden 60 dB onset overshoots by 0.4 dB at 15 ms, 2.2 dB at 10 ms.
      agc(0.1f, 100.0f, 30.0f, 15.0f, audio_max_sps) {

    base_audio_compression = audio_compression;
    this->encoder = make_audio_encoder(audio_compression, 1);


    unique_id = generate_unique_id();
    frame_num = 0;

    // Audio demodulation scratch data structures
    audio_fft_input =
        fftwf_malloc_unique_ptr<std::complex<float>>(audio_fft_size);
    audio_complex_baseband =
        fftwf_malloc_unique_ptr<std::complex<float>>(audio_fft_size);
    audio_complex_baseband_prev =
        fftwf_malloc_unique_ptr<std::complex<float>>(audio_fft_size);
    audio_complex_baseband_carrier =
        fftwf_malloc_unique_ptr<std::complex<float>>(audio_fft_size);
    audio_complex_baseband_carrier_prev =
        fftwf_malloc_unique_ptr<std::complex<float>>(audio_fft_size);

    audio_real.resize(audio_fft_size);
    audio_real_prev.resize(audio_fft_size);
    audio_fft_input_h =
        fftwf_malloc_unique_ptr<std::complex<float>>(audio_fft_size);
    audio_hilb.assign(audio_fft_size, 0.0f);
    audio_hilb_prev.assign(audio_fft_size, 0.0f);
    // Allocate 2x for stereo interleaved use (C-QUAM path writes
    // [L0,R0,L1,R1,...] so needs audio_fft_size elements, not half).
    audio_real_int16.resize(audio_fft_size * 2);

    // Pre-allocate C-QUAM channel buffers (audio_fft_size / 2 samples each)
    cquam_L.resize(audio_fft_size / 2);
    cquam_R.resize(audio_fft_size / 2);

    dc = DCBlocker<float>(audio_max_sps / 750 * 2);
    ma = MovingAverage<float>(10);
    mm = MovingMode<int>(10);

    // Initialize noise gate with default preset (disabled by default)
    noise_gate.set_preset("balanced");
    noise_gate.set_enabled(false); // Disabled by default, user must enable

    // AGC enabled by default for backward compatibility
    agc_enabled = true;

#ifdef HAS_LIQUID
    mixer = nco_crcf_create(LIQUID_NCO);
    nco_crcf_pll_set_bandwidth(mixer, 0.001f);
#endif

    {
        std::scoped_lock lg(fftwf_planner_mutex);
        fftwf_plan_with_nthreads(1);
        p_complex = fftwf_plan_dft_1d(
            audio_fft_size, (fftwf_complex *)audio_fft_input.get(),
            (fftwf_complex *)audio_complex_baseband.get(), FFTW_BACKWARD,
            FFTW_MEASURE);
        p_complex_carrier = fftwf_plan_dft_1d(
            audio_fft_size, (fftwf_complex *)audio_fft_input.get(),
            (fftwf_complex *)audio_complex_baseband_carrier.get(),
            FFTW_BACKWARD, FFTW_MEASURE);
        p_real = fftwf_plan_dft_c2r_1d(audio_fft_size,
                                       (fftwf_complex *)audio_fft_input.get(),
                                       audio_real.data(), FFTW_MEASURE);
        p_real_h = fftwf_plan_dft_c2r_1d(audio_fft_size,
                                         (fftwf_complex *)audio_fft_input_h.get(),
                                         audio_hilb.data(), FFTW_MEASURE);
    }

    // C-QUAM AM stereo initialization
    am_stereo = false;

    // --- User-tracking fields ---
    // ip_from_hdl() returns the raw remote endpoint string, e.g. "82.x.x.x:54321".
    // Strip the port so ip_address holds a plain IP suitable for display,
    // private-range checks, and geo API lookups.
    ip_address   = strip_port(sender.ip_from_hdl(hdl));
    connected_at = std::chrono::steady_clock::now();

    // Geo lookup — run in background so constructor returns immediately.
    //
    // FIX (weak_from_this in constructor): enable_shared_from_this only
    // registers the internal weak reference AFTER the constructor returns,
    // so weak_from_this() called here always yields an empty weak_ptr and
    // weak.lock() always returns null — geo_location was never being written.
    //
    // Safe fix: capture shared_ptr copies of the two members that the thread
    // needs to write.  These shared_ptrs are independent of the AudioClient
    // lifetime so the write is safe even if the client disconnects before
    // the HTTP lookup completes (typically 1–3 s).
    {
        std::string ip_copy = ip_address;
        auto geo_loc_ptr   = geo_location_ptr;
        auto geo_mtx_ptr   = geo_mutex_ptr;
        std::thread([geo_loc_ptr, geo_mtx_ptr, ip_copy]() {
            std::string result = lookup_geo(ip_copy);
            std::lock_guard<std::mutex> lk(*geo_mtx_ptr);
            *geo_loc_ptr = result;
        }).detach();
    }
}

const char *AudioClient::get_mode_str() const {
    // FIX: load atomics once so switch/comparisons use a consistent snapshot.
    const auto demod   = demodulation.load(std::memory_order_relaxed);
    const auto stereo  = am_stereo.load(std::memory_order_relaxed);
    if (demod == AM && stereo) return "am-s";
    switch (demod) {
        case USB: return "usb";
        case LSB: return "lsb";
        case AM:  return "am";
        case FM:  return "fm";
        default:  return "iq";
    }
}

void AudioClient::set_audio_range(int l, double m, int r) {
    // FIX (data race / SIGSEGV): set_audio_range and on_close both mutate the
    // stored iterator `it` under signal_slice_mtx.  The race:
    //   1. set_audio_range calls extract(it) — node is removed from the tree,
    //      `it` is now a dangling handle to an extracted node.
    //   2. on_close fires on the websocketpp IO thread before insert() runs
    //      and calls erase(it) on the already-extracted node.
    //   3. _Rb_tree_rebalance_for_erase walks a detached node → SIGSEGV.
    //
    // Fix: double-check `closed` before and after acquiring the lock so that
    // exactly one of set_audio_range / on_close touches the tree.
    if (closed.load()) return;

    audio_mid = m;
    this->l = l;
    this->r = r;

    // Change the data structures to reflect the changes
    {
        std::scoped_lock lk(signal_slice_mtx);
        // Re-check under the lock: on_close() may have erased `it` between
        // the load above and acquiring signal_slice_mtx here.
        if (closed.load()) return;

        auto node = signal_slices.extract(it);
        if (node.empty()) return;   // iterator was already invalid — bail out
        node.key() = {l, r};
        it = signal_slices.insert(std::move(node));
    }
    sender.broadcast_signal_changes(unique_id, l, m, r, ip_address,
                                    is_internal_tap.load(std::memory_order_acquire));
}

void AudioClient::set_audio_demodulation(demodulation_mode demodulation) {
    if (demodulation == IQ && this->demodulation != IQ) {
        iq_gain = 0.0f;   // the IQ level control starts afresh
        iq_rms = 0.0f;
        iq_noise = 0.0f;
    }
    this->demodulation = demodulation;

    // Mode-dependent AGC profile, mirroring what on_demodulation_message()
    // does for browser clients. Every Kiwi client reaches the demodulator ONLY
    // through here -- "SET mod=" is translated into this call -- so without
    // this it kept whatever profile the AGC was constructed with (SSB, see
    // AGC::AGC) no matter what it tuned to, and AM ran with SSB hang and
    // release timing.
    //
    // Deliberately NOT calling set_am_stereo(): that rebuilds the encoder as
    // Opus or FLAC, which for a Kiwi client would throw away the KiwiSndEncoder
    // mid-session and break the bridge. am_stereo and sam_enabled both default
    // to false, so a Kiwi client gets the envelope detector on AM -- which is
    // what "SET mod=am" means to a Kiwi client anyway. C-QUAM stays reachable
    // only through the browser path, which owns the encoder swap.
    {
        std::scoped_lock lk(agc_mtx_);
        agc.reset();
        if (demodulation == AM) {
            if (am_stereo.load(std::memory_order_relaxed)) {
                agc.configureForQUAM();
            } else {
                agc.configureForAM();
            }
        } else {
            agc.configureForSSB();
        }
    }
}

std::unique_ptr<AudioEncoder>
AudioClient::make_audio_encoder(audio_compressor codec, int channels, int scale) {
    if (codec == AUDIO_PCM) {
        // Raw PCM needs no configuration — no sample rate, blocksize or channel
        // setup. The autorun loopback client is mono; PcmEncoder ships int16 LE.
        return std::make_unique<PcmEncoder>(hdl, sender);
    }
    if (codec == AUDIO_KIWI_PCM) {
        return std::make_unique<KiwiSndEncoder>(hdl, sender);
    }
#ifdef HAS_LIBOPUS
    if (codec == AUDIO_OPUS) {
        return std::make_unique<OpusAudioEncoder>(hdl, sender, audio_rate,
                                                  channels);
    }
#endif
    // FLAC (also the fallback when Opus is requested but not compiled in).
    auto flac_encoder = std::make_unique<FlacEncoder>(hdl, sender);
    flac_encoder->set_channels(channels);
    flac_encoder->set_verify(false);
    flac_encoder->set_sample_rate(audio_rate * scale);
    flac_encoder->set_bits_per_sample(16);
    flac_encoder->configure_flac(FlacMode::Balanced); // good params + streamable_subset(true)
    flac_encoder->set_streamable_subset(false);        // CRITICAL: override AFTER configure_flac!
                                                       // configure_flac forces streamable_subset=true which only allows
                                                       // specific power-of-2 blocksizes (256,512,1024...). Our frame size
                                                       // (audio_fft_size/2 ≈ 394) is not valid → libFLAC silently ignores
                                                       // set_blocksize() and falls back to 1024 → buffering → tremor!
    flac_encoder->set_blocksize(audio_fft_size * scale / 2);  // exact match to process() call size → no buffering
    // Before init(): init() sends the stream header, and the page has to know
    // the rate from that very first packet to build the right decoder for it.
    if (scale > 1) flac_encoder->set_iq_meta(scale, false);
    flac_encoder->init();
    return flac_encoder;
}

void AudioClient::on_set_codec_message(std::string &codec) {
    // Only "pcm" is honoured here; it is a one-way pin for the internal autorun
    // loopback client. Unknown codecs are ignored so a stray message from a
    // normal client can never disturb its FLAC/Opus stream.
    if (codec != "pcm") {
        return;
    }
    codec_pinned_pcm = true;
    std::scoped_lock lk(encoder_mtx_);
    if (encoder) {
        encoder->finish_encoder();
    }
    encoder = make_audio_encoder(AUDIO_PCM, 1);
}

void AudioClient::set_am_stereo(bool enable) {
    // A PCM-pinned client (autorun decoder) must never be swapped to Opus/FLAC.
    if (codec_pinned_pcm.load()) {
        am_stereo = enable;
        return;
    }
    // If switching away from stereo, cleanup SAM PLL state
    if (!enable && am_stereo) {
        cleanup_sam(this);
    }

    am_stereo = enable;

    // Keep backend AGC profile aligned with AM mono vs C-QUAM stereo.
    if (demodulation == AM) {
        std::scoped_lock lk(agc_mtx_);
        agc.reset();
        if (am_stereo) {
            agc.configureForQUAM();
        } else {
            agc.configureForAM();
        }
    }

    // Only create/reset the SAM PLL when enabling stereo.
    if (enable) {
        auto sam = get_sam(this, audio_rate);
        sam->set_stereo_mode(true);
        sam->reset(); // clears theta, acc, and internal DC blocker state
    }

    // Recreate encoder with the correct channel count AND codec.
    //
    // Codec policy: C-QUAM sounds better on Opus (its joint-stereo/perceptual
    // coding smooths the noisy L−R difference channel), while FLAC's lossless
    // reproduction is required for FAX/SSTV/digital and precise timing.  So we
    // force Opus while stereo is active and restore the configured default
    // (base_audio_compression, normally FLAC) when stereo turns off.  The
    // per-packet `codec` label (see audio.cpp) tells the browser to rebuild its
    // decoder to match, so the swap is transparent to the client.
    {
        std::scoped_lock lk(encoder_mtx_);
        if (encoder) {
            encoder->finish_encoder();

            // Stereo (2) if C-QUAM enabled, else mono (1).
            const int channels = enable ? 2 : 1;
#ifdef HAS_LIBOPUS
            // Use Opus for C-QUAM only when the client can actually decode it
            // (it advertises this via "codec_caps"; defaults true).  A client
            // that disabled Opus stays on the configured default (FLAC).
            const audio_compressor codec =
                (enable && client_opus_ok.load()) ? AUDIO_OPUS
                                                  : base_audio_compression;
#else
            // No Opus available — stay on the configured default (FLAC).
            const audio_compressor codec = base_audio_compression;
#endif
            encoder = make_audio_encoder(codec, channels);
        }
    }
}

const std::string &AudioClient::get_unique_id() { return unique_id; }

void AudioClient::iq_level_pack(std::complex<float> *bb, int n,
                                std::complex<float> *buf, int len,
                                int32_t *out16) {
    // Zero-IF I/Q for DRM and listeners: no impulse blanker, noise gate, AGC
    // or DC removal -- each of them breaks OFDM. Only a slow gain (~3 s) holds
    // the RMS near -20 dBFS, cut at once on clipping; a listener's gain may
    // also not lift the band noise above -45 dBFS (see send_audio).
    const bool listener =
        !(is_internal_tap.load(std::memory_order_relaxed) &&
          codec_pinned_pcm.load(std::memory_order_relaxed));
    float pow_sum = 0.0f, peak = 0.0f;
    for (int i = 0; i < n; i++) {
        const float p2 = std::norm(bb[i]);
        pow_sum += p2;
        peak = std::max(peak, p2);
    }
    const float rms = std::sqrt(pow_sum / n);
    peak = std::sqrt(peak);
    if (iq_rms <= 0.0f) iq_rms = rms;
    iq_rms += (rms - iq_rms) * 0.012f;   // ~3 s at 28.6 frames/s
    if (listener && len > 8 && rms > 0.0f) {
        // Noise floor from the spectrum, not the waveform: the
        // quietest 10 % of the passband bins. Noise bin power is
        // exponentially distributed, so its 10th percentile is
        // 0.105 x the mean; a station would have to fill over 90 %
        // of the 12 kHz to move it. Scaled onto the time-domain
        // RMS by Parseval: rms^2 is proportional to the bin sum.
        iq_bin_pow.resize(len);
        double bin_sum = 0.0;
        for (int i = 0; i < len; i++) {
            iq_bin_pow[i] = std::norm(buf[i]);
            bin_sum += iq_bin_pow[i];
        }
        auto p10 = iq_bin_pow.begin() + len / 10;
        std::nth_element(iq_bin_pow.begin(), p10, iq_bin_pow.end());
        if (bin_sum > 0.0) {
            const double noise_share =
                std::min(1.0, (*p10 / 0.1054) * len / bin_sum);
            const float nr = rms * static_cast<float>(std::sqrt(noise_share));
            if (iq_noise <= 0.0f) iq_noise = nr;
            iq_noise += (nr - iq_noise) * 0.03f;   // ~1 s
        }
    }
    if (iq_rms > 1e-12f) {
        float want = 0.1f / iq_rms;
        if (listener && iq_noise > 1e-12f)
            want = std::min(want, 0.0056f / iq_noise);   // -45 dBFS
        iq_gain = (iq_gain <= 0.0f) ? want : iq_gain + (want - iq_gain) * 0.012f;
    }
    if (peak * iq_gain > 0.9f && peak > 0.0f) iq_gain = 0.9f / peak;
    for (int i = 0; i < n; i++) {
        out16[i * 2] = std::clamp(static_cast<int32_t>(
            bb[i].real() * iq_gain * 32767.0f), -32768, 32767);
        out16[i * 2 + 1] = std::clamp(static_cast<int32_t>(
            bb[i].imag() * iq_gain * 32767.0f), -32768, 32767);
    }
}

// ── Wide IQ ──────────────────────────────────────────────────────────────
// Scratch and IFFT plan for one scale, made outside encoder_mtx_ (planning
// takes a moment) and kept for the client's lifetime.
void AudioClient::prepare_wide(int scale) {
    if (scale < 2 || scale > IQ_MAX_SCALE || wide_[scale].plan) return;
    WideIq w;
    w.n = audio_fft_size * scale;
    w.input   = fftwf_malloc_unique_ptr<std::complex<float>>(w.n);
    w.bb      = fftwf_malloc_unique_ptr<std::complex<float>>(w.n);
    w.bb_prev = fftwf_malloc_unique_ptr<std::complex<float>>(w.n);
    std::fill(w.bb.get(), w.bb.get() + w.n, std::complex<float>(0.0f, 0.0f));
    std::fill(w.bb_prev.get(), w.bb_prev.get() + w.n, std::complex<float>(0.0f, 0.0f));
    w.out16.resize(w.n);                    // n/2 frames of I,Q
    {
        std::scoped_lock lg(fftwf_planner_mutex);
        fftwf_plan_with_nthreads(1);
        w.plan = fftwf_plan_dft_1d(w.n, (fftwf_complex *)w.input.get(),
                                   (fftwf_complex *)w.bb.get(), FFTW_BACKWARD,
                                   FFTW_ESTIMATE);
    }
    std::scoped_lock lk(encoder_mtx_);
    if (!wide_[scale].plan) wide_[scale] = std::move(w);
    else { std::scoped_lock lg(fftwf_planner_mutex); fftwf_destroy_plan(w.plan); }
}

// Take the scale the listener asked for, as far as the limit allows, and give
// the stream an encoder at that rate. Caller holds encoder_mtx_ and has called
// prepare_wide(want).
void AudioClient::apply_iq_scale_locked(int want) {
    want = std::clamp(want, 1, g_iq_wide_max_scale.load());
    if (want > 1 && !wide_[want].plan) want = 1;
    iq_busy = false;
    if (want > 1 && !holds_wide_slot) {
        const int limit = g_iq_wide_limit.load();
        int cur = g_iq_wide_active.load();
        for (;;) {
            if (limit > 0 && cur >= limit) { iq_busy = true; want = 1; break; }
            if (g_iq_wide_active.compare_exchange_weak(cur, cur + 1)) { holds_wide_slot = true; break; }
        }
    }
    if (want == 1 && holds_wide_slot) {
        g_iq_wide_active.fetch_sub(1);
        holds_wide_slot = false;
    }
    if (want == iq_scale.load() && encoder) {
        encoder->set_iq_meta(want, iq_busy);   // the busy note may have changed
        return;
    }
    if (want > 1) {
        WideIq &w = wide_[want];
        std::fill(w.bb.get(), w.bb.get() + w.n, std::complex<float>(0.0f, 0.0f));
        std::fill(w.bb_prev.get(), w.bb_prev.get() + w.n, std::complex<float>(0.0f, 0.0f));
    }
    if (encoder) encoder->finish_encoder();
    encoder = make_audio_encoder(AUDIO_FLAC, 2, want);
    if (iq_busy) encoder->set_iq_meta(1, true);
    iq_gain = 0.0f;   // the level control starts afresh at the new width
    iq_rms = 0.0f;
    iq_noise = 0.0f;
    iq_scale = want;
}

void AudioClient::release_wide_locked() {
    if (holds_wide_slot) {
        g_iq_wide_active.fetch_sub(1);
        holds_wide_slot = false;
    }
    iq_busy = false;
    iq_scale = 1;
}

void AudioClient::on_iq_width_message(int khz) {
    int want = khz >= 48 ? 4 : khz >= 24 ? 2 : 1;
    want = std::min(want, g_iq_wide_max_scale.load());
    iq_wanted = want;
    if (demodulation.load() != IQ) return;              // used when IQ is picked
    if (is_internal_tap.load(std::memory_order_acquire)) return;   // taps stay 12 kHz
    if (codec_pinned_pcm.load()) return;
    if (want > 1) prepare_wide(want);
    std::scoped_lock lk(encoder_mtx_);
    apply_iq_scale_locked(want);
}

int AudioClient::max_window_bins() const {
    return audio_fft_size * std::max(1, g_iq_wide_max_scale.load());
}

// One frame of wide IQ: the same zero-IF extraction as the 12 kHz IQ, with an
// IFFT `scale` times larger, so the stream runs at scale x the audio rate and
// covers scale x the bandwidth. Runs under encoder_mtx_, so the scale and the
// encoder cannot change halfway through a frame.
void AudioClient::send_wide_iq(std::complex<float> *buf, size_t frame_num, int scale) {
    std::scoped_lock lk(encoder_mtx_);
    if (iq_scale.load() != scale || !encoder) return;   // changed just now: skip it
    WideIq &w = wide_[scale];
    if (!w.plan) return;
    const int N = w.n;
    const int audio_l = 0;
    const int audio_r = r - l;
    const int audio_m = floor(audio_mid) - l;
    const int audio_m_idx = floor(audio_mid);
    const int len = audio_r - audio_l;
    const float average_power = std::accumulate(
        buf, buf + len, 0.0f,
        [](float a, std::complex<float> &b) { return a + std::norm(b); });

    std::fill(w.input.get(), w.input.get() + N, std::complex<float>(0.0f, 0.0f));
    const int pos_copy_l = std::max(audio_l, audio_m);
    const int pos_copy_r = std::min(audio_r, audio_m + N / 2);
    if (pos_copy_r >= pos_copy_l)
        std::copy(buf + pos_copy_l - audio_l, buf + pos_copy_r - audio_l,
                  w.input.get() + pos_copy_l - audio_m);
    const int neg_copy_l = std::max(audio_l, audio_m - N / 2 + 1);
    const int neg_copy_r = std::min(audio_r, audio_m);
    if (neg_copy_r >= neg_copy_l)
        std::copy(buf + neg_copy_l - audio_l, buf + neg_copy_r - audio_l,
                  w.input.get() + N - (audio_m - neg_copy_l));

    std::copy(w.bb.get() + N / 2, w.bb.get() + N, w.bb_prev.get());
    fftwf_execute(w.plan);
    // Same 50 %-overlap sign rule as the 12 kHz path: it depends on the
    // centre bin and the frame, not on the IFFT size.
    if (frame_num % 2 == 1 && ((audio_m_idx % 2 == 0 && !is_real) ||
                               (audio_m_idx % 2 == 1 && is_real)))
        dsp_negate_complex(w.bb.get(), N);
    dsp_add_complex(w.bb.get(), w.bb_prev.get(), N / 2);
    // Sub-bin remainder of the dial, as in send_audio(): 0 Hz sits at
    // floor(audio_mid), so rotate the finished half to put the dial there.
    // One FFT bin is N samples per cycle at this rate as well.
    {
        const double frac = audio_mid - std::floor(audio_mid);
        if (frac * audio_rate / audio_fft_size > 0.1) {
            const double wr = 2.0 * M_PI * frac / N;
            for (int i = 0; i < N / 2; i++) {
                const double a = fine_phase_w + wr * i;
                w.bb[i] *= std::complex<float>((float)std::cos(a), (float)-std::sin(a));
            }
            fine_phase_w = std::fmod(fine_phase_w + wr * (N / 2), 2.0 * M_PI);
        }
    }

    iq_level_pack(w.bb.get(), N / 2, buf, len, w.out16.data());
    encoder->set_data(frame_num, l, audio_mid, r, average_power, 2, false);
    encoder->process(w.out16.data(), N / 2);
    ensure_audio_monitor_thread_runs();
    total_audio_bits_sent.fetch_add(static_cast<size_t>(N / 2) * 2 * 16,
                                    std::memory_order_relaxed);
}

// Does the demodulation and sends the audio to the client.
// buf is given offset by l.
void AudioClient::send_audio(std::complex<float> *buf, size_t frame_num) {
    try {
        // FIX (data race / consistency): load the two atomic mode flags once
        // so every branch within this frame sees the same values.  Without a
        // snapshot a mode change arriving mid-function could, for example,
        // make the C-QUAM branch write audio_real_prev as the R-channel buffer
        // while the quantisation block at the bottom treats it as overlap-add
        // scratch, producing a corrupted frame.
        const demodulation_mode demod    = demodulation.load(std::memory_order_relaxed);
        const bool              stereo   = am_stereo.load(std::memory_order_relaxed);
        const bool              agc_on   = agc_enabled.load(std::memory_order_relaxed);
        bool cquam_pilot = false;   // C-QUAM stereo active this frame (packet "pilot")
        float am_carrier = 0.0f;    // AM: mean envelope of this frame (carrier AGC)
        float am_presence = 99.0f;  // AM: carrier-to-noise over the passband, dB
        float am_noise = 0.0f;      // AM: noise rms (gain ceiling in the carrier AGC)

        // SAM lock indicator defaults off; only the mono-SAM branch sets it.
        sam_locked.store(false, std::memory_order_relaxed);
        sam_offset_hz.store(NAN, std::memory_order_relaxed);
        sam_quality.store(NAN, std::memory_order_relaxed);

        if (demod == IQ) {
            const int scale = iq_scale.load(std::memory_order_acquire);
            if (scale > 1) { send_wide_iq(buf, frame_num, scale); return; }
        }

        // buf is pre-offset by l, so all local indices are relative to l.
        const int audio_l = 0;          // start of buf in relative coords (= l - l)
        const int audio_r = r - l;
        const int audio_m = floor(audio_mid) - l;
        const int audio_m_idx = floor(audio_mid);
        // Sub-bin part of the dial, corrected after the SSB IFFT (see
        // ssb_hilbert). Below ~0.1 Hz it is not worth the work.
        const double fine_frac = audio_mid - std::floor(audio_mid);
        const bool fine_on = (demod == USB || demod == LSB) &&
                             fine_frac * audio_rate / audio_fft_size > 0.1;
        // Hilbert companion of the frame just made by p_real: the same bins
        // times -j (DC and Nyquist zeroed). For LSB the frame was reversed in
        // time afterwards, and H{p(-n)} = -H{p}(-n), so reverse and negate.
        // (FFTW's c2r overwrites its input, so the -j copy is taken first.)
        // The complex baseband (AM, SAM, C-QUAM, FM, IQ) has the same sub-bin
        // remainder: its 0 Hz sits at floor(audio_mid), so a carrier on the
        // dial came out `frac` bins ABOVE zero -- SAM always read + a few Hz.
        // Rotating the finished half by e^{-j*a} puts the dial at 0 Hz.
        const bool fine_c_on = (demod == AM || demod == FM || demod == IQ) &&
                               fine_frac * audio_rate / audio_fft_size > 0.1;
        const double fine_w = 2.0 * M_PI * fine_frac / audio_fft_size;
        auto rotate_half = [&](std::complex<float> *z) {
            for (int i = 0; i < audio_fft_size / 2; i++) {
                const double a = fine_phase_c + fine_w * i;
                z[i] *= std::complex<float>((float)std::cos(a), (float)-std::sin(a));
            }
        };

        auto ssb_hilbert_prep = [&]() {
            const int nh = audio_fft_size / 2;
            for (int k = 0; k <= nh; k++) {
                const std::complex<float> v = audio_fft_input[k];
                audio_fft_input_h[k] = std::complex<float>(v.imag(), -v.real());
            }
            audio_fft_input_h[0] = 0.0f;
            audio_fft_input_h[nh] = 0.0f;
        };
        auto ssb_hilbert = [&](bool lsb) {
            fftwf_execute(p_real_h);
            if (lsb) {
                std::reverse(audio_hilb.begin(), audio_hilb.end());
                dsp_negate_float(audio_hilb.data(), audio_fft_size);
            }
        };

        int len = audio_r - audio_l;
        // If the user requested the raw IQ signal, do not demodulate
        if (type == SIGNAL) {
            sender.send_binary_packet(hdl, buf,
                                      sizeof(std::complex<float>) * len);
            return;
        }

        float average_power = std::accumulate(
            buf, buf + len, 0.0f,
            [](float a, std::complex<float> &b) { return a + std::norm(b); });


        // Main demodulation logic for the frequency
        if (demod == USB || demod == LSB) {
            if (demod == USB) {
                // For USB, just copy the bins to the audio frequencies
                std::fill(audio_fft_input.get(),
                          audio_fft_input.get() + audio_fft_size, 0.0f);
                // User requested for [l, r)
                // IFFT bins are [audio_m, audio_m + audio_fft_size)
                // intersect and copy
                int copy_l = std::max(audio_l, audio_m);
                int copy_r = std::min(audio_r, audio_m + audio_fft_size);
                if (copy_r >= copy_l) {
                    std::copy(buf + copy_l - audio_l, buf + copy_r - audio_l,
                            audio_fft_input.get() + copy_l - audio_m);
                }
                if (fine_on) ssb_hilbert_prep();
                fftwf_execute(p_real);
                if (fine_on) ssb_hilbert(false);
            } else if (demod == LSB) {
                // For LSB, just copy the inverted bins to the audio frequencies
                std::fill(audio_fft_input.get(),
                          audio_fft_input.get() + audio_fft_size, 0.0f);
                // User requested for [l, r)
                // IFFT bins are [audio_m - audio_fft_size + 1, audio_m + 1)
                // intersect and copy
                int copy_l = std::max(audio_l, audio_m - audio_fft_size + 1);
                int copy_r = std::min(audio_r, audio_m + 1);
                // last element should be at audio_fft_size - 1
                if (copy_r >= copy_l) {
                    std::reverse_copy(buf + copy_l - audio_l,
                                    buf + copy_r - audio_l,
                                    audio_fft_input.get() + audio_m - copy_r + 1);
                }
                if (fine_on) ssb_hilbert_prep();
                fftwf_execute(p_real);
                std::reverse(audio_real.begin(), audio_real.end());
                if (fine_on) ssb_hilbert(true);
            }
            // On every other frame, the audio waveform is inverted due to the
            // 50% overlap. This only happens when downconverting by either even
            // or odd bins, depending on modulation.
            if (demod == USB && frame_num % 2 == 1 &&
                ((audio_m_idx % 2 == 0 && !is_real) ||
                 (audio_m_idx % 2 == 1 && is_real))) {
                dsp_negate_float(audio_real.data(), audio_fft_size);
                if (fine_on) dsp_negate_float(audio_hilb.data(), audio_fft_size);
            } else if (demod == LSB && frame_num % 2 == 1 &&
                       ((audio_m_idx % 2 == 0 && !is_real) ||
                        (audio_m_idx % 2 == 1 && is_real))) {
                dsp_negate_float(audio_real.data(), audio_fft_size);
                if (fine_on) dsp_negate_float(audio_hilb.data(), audio_fft_size);
            }

            // Overlap and add the audio waveform, due to the 50% overlap
            dsp_add_float(audio_real.data(), audio_real_prev.data(),
                          audio_fft_size / 2);

            // Remove the sub-bin remainder of the dial: USB comes out `frac`
            // bins high, LSB `frac` bins low. z = x + j*h is the analytic
            // audio; Re{z * e^{-j a}} shifts it down, Re{z * e^{+j a}} up.
            // Only the finished half [0, N/2) is touched -- the second half
            // still goes to audio_real_prev untouched for the next frame.
            if (fine_on) {
                const int half = audio_fft_size / 2;
                dsp_add_float(audio_hilb.data(), audio_hilb_prev.data(), half);
                std::copy(audio_hilb.begin() + half, audio_hilb.end(),
                          audio_hilb_prev.begin());
                const double w = 2.0 * M_PI * fine_frac / audio_fft_size;
                const double sgn = demod == USB ? 1.0 : -1.0;
                for (int i = 0; i < half; i++) {
                    const double a = fine_phase + w * i;
                    audio_real[i] = (float)(audio_real[i] * std::cos(a) +
                                            sgn * audio_hilb[i] * std::sin(a));
                }
                fine_phase = std::fmod(fine_phase + w * half, 2.0 * M_PI);
            } else {
                fine_phase = 0.0;
                std::fill(audio_hilb_prev.begin(), audio_hilb_prev.end(), 0.0f);
            }
        } else if (demod == AM || demod == FM || demod == IQ) {
            // For AM/SAM/FM/IQ, copy the bins to the complex baseband frequencies
            std::fill(audio_fft_input.get(),
                      audio_fft_input.get() + audio_fft_size, 0.0f);

            // Bins are [audio_l, audio_r)
            // Positive IFFT bins are [audio_m, audio_m + audio_fft_size / 2)
            // Negative IFFT bins are [audio_m - audio_fft_size / 2 + 1, audio_m)
            // intersect and copy
            int pos_copy_l = std::max(audio_l, audio_m);
            int pos_copy_r = std::min(audio_r, audio_m + audio_fft_size / 2);
            if (pos_copy_r >= pos_copy_l) {
                std::copy(buf + pos_copy_l - audio_l,
                          buf + pos_copy_r - audio_l,
                          audio_fft_input.get() + pos_copy_l - audio_m);
            }
            int neg_copy_l =
                std::max(audio_l, audio_m - audio_fft_size / 2 + 1);
            int neg_copy_r = std::min(audio_r, audio_m);
            // last element should be at audio_fft_size - 1
            if (neg_copy_r >= neg_copy_l) {
                std::copy(buf + neg_copy_l - audio_l,
                          buf + neg_copy_r - audio_l,
                          audio_fft_input.get() + audio_fft_size -
                              (audio_m - neg_copy_l));
            }

            auto prev = audio_complex_baseband[audio_fft_size / 2 - 1];
            std::copy(audio_complex_baseband.get() + audio_fft_size / 2,
                      audio_complex_baseband.get() + audio_fft_size,
                      audio_complex_baseband_prev.get());

            if (demod == AM) {
                // Carrier reconstruction for envelope detection
                std::copy(audio_complex_baseband_carrier.get() +
                              audio_fft_size / 2,
                          audio_complex_baseband_carrier.get() + audio_fft_size,
                          audio_complex_baseband_carrier_prev.get());
            }

            // Copy the bins to the complex baseband frequencies
            fftwf_execute(p_complex);

            if (demod == AM) {
                // Keep only the low frequencies < 500Hz for carrier estimation
                int cutoff = 500 * audio_fft_size / audio_rate;
                std::fill(audio_fft_input.get() + cutoff,
                          audio_fft_input.get() + audio_fft_size - cutoff,
                          0.0f);
                fftwf_execute(p_complex_carrier);
            }

            if (frame_num % 2 == 1 && ((audio_m_idx % 2 == 0 && !is_real) ||
                                       (audio_m_idx % 2 == 1 && is_real))) {
                // If the center frequency is even and the frame number is odd,
                // or if the center frequency is odd and the frame number is
                // even, then the signal is inverted.
                dsp_negate_complex(audio_complex_baseband.get(),
                                   audio_fft_size);
                if (demod == AM) {
                    dsp_negate_complex(audio_complex_baseband_carrier.get(),
                                       audio_fft_size);
                }
            }

            dsp_add_complex(audio_complex_baseband.get(),
                            audio_complex_baseband_prev.get(),
                            audio_fft_size / 2);
            if (fine_c_on) rotate_half(audio_complex_baseband.get());
            auto advance_c = [&]() {
                if (fine_c_on) fine_phase_c = std::fmod(fine_phase_c + fine_w * (audio_fft_size / 2), 2.0 * M_PI);
            };
            if (demod != AM) advance_c();   // AM advances after its carrier copy

            if (demod == IQ) {
                // Zero-IF I/Q for DRM: no impulse blanker, noise gate, AGC or
                // DC removal — each of them breaks OFDM. Only a slow gain
                // (~3 s) holds the RMS near -20 dBFS, cut at once on clipping.
                //
                // A listener (browser or Kiwi) gets one more rule, Kiwi's AGC
                // threshold in effect: the gain may not lift the band noise
                // above -45 dBFS. Without it an empty frequency was raised to
                // the same -20 dBFS as a broadcast station -- 12 kHz of hiss at
                // full level. The DRM tap keeps the plain rule: its decoder
                // wants the level, not the quiet.
                const int n = audio_fft_size / 2;
                iq_level_pack(audio_complex_baseband.get(), n, buf, len,
                              audio_real_int16.data());
                {
                    std::scoped_lock lk(encoder_mtx_);
                    encoder->set_data(frame_num, audio_l, audio_mid, audio_r,
                                      average_power, 2, false);
                    encoder->process(audio_real_int16.data(), n);
                }
                ensure_audio_monitor_thread_runs();
                total_audio_bits_sent.fetch_add(static_cast<size_t>(n) * 2 * 16,
                                                std::memory_order_relaxed);
                return;
            }

            // Aggressive complex impulse blanker on newly-accumulated baseband
            apply_impulse_blanker_complex(audio_complex_baseband.get(),
                                          audio_fft_size / 2);

            if (demod == AM) {
                dsp_add_complex(audio_complex_baseband_carrier.get(),
                                audio_complex_baseband_carrier_prev.get(),
                                audio_fft_size / 2);
                // same rotation as the baseband, so the PLL's carrier lines up
                if (fine_c_on) rotate_half(audio_complex_baseband_carrier.get());
                advance_c();

                // Also blank impulses on the SAM carrier reconstruction
                apply_impulse_blanker_complex(audio_complex_baseband_carrier.get(),
                                              audio_fft_size / 2);

                // Carrier level for the AM AGC: the frame's mean envelope (the
                // modulation averages out; it is the carrier amplitude on a
                // station).  Mean power too, for the noise level below.
                double am_env = 0.0, am_pow = 0.0;
                {
                    double acc_e = 0.0, acc_p = 0.0;
                    for (int i = 0; i < audio_fft_size / 2; i++) {
                        acc_e += std::abs(audio_complex_baseband[i]);
                        acc_p += std::norm(audio_complex_baseband[i]);
                    }
                    am_env = acc_e / (audio_fft_size / 2);
                    am_pow = acc_p / (audio_fft_size / 2);
                    am_carrier = (float)am_env;
                }
                // How strong is the carrier against the noise?
                // Each passband bin's power (~14 Hz bins on the RX888),
                // averaged over ~0.5 s so the noise bins settle near their
                // median.  Any carrier offset inside the passband counts.
                if (audio_r > 8) {
                    if ((int)am_bin_avg.size() != audio_r || am_avg_l != l) {
                        am_bin_avg.assign(audio_r, 0.0f);
                        am_avg_l = l;
                        am_pow_avg = 0.0f;
                    }
                    const float a_avg = 1.0f - std::exp(-(audio_fft_size / 2.0f) / audio_rate / 0.5f);
                    thread_local std::vector<float> pw;
                    pw.resize(audio_r);
                    int ipk = 0;
                    const bool fresh = am_bin_avg[0] == 0.0f;
                    for (int i = 0; i < audio_r; i++) {
                        const float p = std::norm(buf[i]);
                        am_bin_avg[i] = fresh ? p : am_bin_avg[i] + a_avg * (p - am_bin_avg[i]);
                        pw[i] = am_bin_avg[i];
                        if (pw[i] > pw[ipk]) ipk = i;
                    }
                    // Carrier = the peak bin and its neighbours (the window
                    // spreads it); noise = median bin x passband bins.
                    float car = pw[ipk];
                    if (ipk > 0) car += pw[ipk - 1];
                    if (ipk + 1 < audio_r) car += pw[ipk + 1];
                    std::nth_element(pw.begin(), pw.begin() + audio_r / 2, pw.end());
                    const float med = pw[audio_r / 2];
                    // Carrier-to-noise over the whole passband (2026-11-26,
                    // night: empty channels -21..-22 dB, distant buried
                    // carriers -9..-1, weak real stations ~0..+4, locals ~+20).
                    am_presence = 10.0f * log10f((car + 1e-30f) / (med * audio_r + 1e-30f));
                    // Noise rms for the AGC's between-stations hiss: the 0.5 s
                    // averaged power, less the carrier's share.
                    const float cn = (car + 1e-30f) / (med * audio_r + 1e-30f);
                    if (am_jump_frames.load(std::memory_order_relaxed) == 0)
                        am_pow_avg = (am_pow_avg <= 0.0f) ? (float)am_pow
                                   : am_pow_avg + a_avg * ((float)am_pow - am_pow_avg);
                    am_noise = std::sqrt(am_pow_avg / (1.0f + cn));
                }

                // Synchronous AM demodulation with PLL (SAM / C-QUAM).
                // Narrow loop for mono SAM (cleaner lock, less phase noise);
                // keep the wider loop for C-QUAM so its strong pilot/carrier
                // acquires fast.  set_loop_bw() does not disturb lock state.
                auto sam = get_sam(this, audio_rate);
                sam->set_loop_bw(stereo ? 50.0 : 20.0);
                if (stereo) {
                    // C-QUAM: decode true stereo (L/R)
                    for (int i = 0; i < audio_fft_size / 2; i++) {
                        float L, R;
                        sam->step_cquam(
                            audio_complex_baseband[i].real(),
                            audio_complex_baseband[i].imag(),
                            L, R
                        );
                        audio_real[i]      = L;
                        audio_real_prev[i] = R; // Right (temporary buffer in stereo mode)
                    }
                    cquam_pilot = sam->cq_pilot;
                } else if (sam_enabled.load(std::memory_order_relaxed)) {
                    // Standard mono SAM: lock the PLL on the reconstructed
                    // carrier (<500 Hz), demodulate the full baseband with it.
                    for (int i = 0; i < audio_fft_size / 2; i++) {
                        audio_real[i] = sam->step(
                            audio_complex_baseband_carrier[i].real(),
                            audio_complex_baseband_carrier[i].imag(),
                            audio_complex_baseband[i].real(),
                            audio_complex_baseband[i].imag()
                        );
                    }
                    // Publish PLL lock state for the AM-button "SAM" indicator.
                    sam_locked.store(sam->locked, std::memory_order_relaxed);
                    sam_offset_hz.store(sam->offset_hz(), std::memory_order_relaxed);
                    sam_quality.store(sam->quality(), std::memory_order_relaxed);
                } else {
                    // Classic envelope (non-synchronous) AM: magnitude of the
                    // complex baseband, DC-blocked to strip the carrier term.
                    // No PLL, so sam_locked stays false (button reads "AM").
                    for (int i = 0; i < audio_fft_size / 2; i++) {
                        const float I = audio_complex_baseband[i].real();
                        const float Q = audio_complex_baseband[i].imag();
                        audio_real[i] = sam->dcblock_mono(sqrtf(I * I + Q * Q));
                    }
                }
            } else if (demod == FM) {
                // Polar discriminator for FM
                polar_discriminator_fm(audio_complex_baseband.get(), prev,
                                       audio_real.data(), audio_fft_size / 2);
            }
        }

        // Decide output channel count (C-QUAM uses true stereo)
        const int out_channels = (demod == AM && stereo) ? 2 : 1;

        if (demod == AM && stereo) {
            // ===== C-QUAM STEREO PROCESSING =====
            // At this point: audio_real[i] = L, audio_real_prev[i] = R

            // Copy into pre-allocated per-instance channel buffers (avoids
            // a heap allocation on every 20 ms frame — same fix as Opus frame_buf).
            // x2: the decoder gives L = (M+S)/2, so centred sound is half the
            // mono detector's level per channel; at the AGC's +20 dB ceiling
            // (weak stations) that made AM-S 6 dB quieter than AM.
            for (int i = 0; i < audio_fft_size / 2; i++) {
                cquam_L[i] = 2.0f * audio_real[i];
                cquam_R[i] = 2.0f * audio_real_prev[i];
            }

            // Optional backend noise gate per channel
            noise_gate.process(cquam_L.data(), audio_fft_size / 2);
            noise_gate.process(cquam_R.data(), audio_fft_size / 2);

            // The same AGC as mono AM (Auto or Fast/Medium/Slow, same peak
            // target and +20 dB ceiling), detected on max(|L|,|R|) with one
            // gain for both channels -- see AGC::process_linked.
            if (agc_on) {
                std::scoped_lock lk(agc_mtx_);
                agc.process_carrier(cquam_L.data(), cquam_R.data(), audio_fft_size / 2, am_carrier, am_noise, am_presence);
            }
            {
                const bool jump = am_jump_step();
                am_jump_guard(cquam_L.data(), cquam_R.data(), audio_fft_size / 2, jump, am_presence);
            }

            // Same output scale as the mono path (x1.5, mono_boost below), so
            // AM and AM-S match on every station.  Extra resolution as in mono
            // (out_scale, the page asks for 8): FLAC carries it as the packet
            // "scale" label; Opus divides it back out and encodes float.  Only
            // with the AGC on -- without it a strong station is near full scale.
            int scale = 1;
            {
                std::scoped_lock lk(encoder_mtx_);
                if (agc_on && encoder) {
                    const std::string &c = encoder->codec();
                    if (c == "flac" || c == "opus")
                        scale = out_scale.load(std::memory_order_relaxed);
                    if (c == "opus" && scale < 8) scale = 8;   // Opus needs no label
                }
            }
            const float mult = 65536.0f / 2.0f * 1.5f * (float)scale;
            for (int i = 0; i < audio_fft_size / 2; i++) {
                audio_real_int16[i * 2]     = (int32_t)std::clamp(cquam_L[i] * mult, -32768.0f, 32767.0f);
                audio_real_int16[i * 2 + 1] = (int32_t)std::clamp(cquam_R[i] * mult, -32768.0f, 32767.0f);
            }

            // size argument is samples-per-channel, not total interleaved samples.
            {
                std::scoped_lock lk(encoder_mtx_);
                encoder->set_data(frame_num, audio_l, audio_mid, audio_r,
                                  average_power, out_channels,
                                  sam_locked.load(std::memory_order_relaxed),
                                  sam_offset_hz.load(std::memory_order_relaxed),
                                  sam_quality.load(std::memory_order_relaxed));
                encoder->set_pilot(cquam_pilot);
                if (am_presence < 90.0f) encoder->set_cnr(am_presence);
                if (encoder->codec() == "flac") {
                    encoder->set_scale(scale);
                } else if (encoder->codec() == "opus") {
                    encoder->set_input_scale(scale);
                } else if (scale > 1) {
                    // swapped to another codec since the scale was chosen
                    for (int i = 0; i < audio_fft_size; i++) audio_real_int16[i] /= scale;
                }
                encoder->process(audio_real_int16.data(), audio_fft_size / 2);
            }
            } else {
            // ===== MONO PROCESSING (USB, LSB, AM mono, FM, etc.) =====

            // FIX: NaN detection previously threw std::runtime_error, which was
            // caught by the outer catch(std::exception&) and silently discarded —
            // making NaN conditions completely invisible in production.
            // Now: log to stderr and zero the frame, then continue normally.
            for (int i = 0; i < audio_fft_size / 2; i++) {
                if (std::isnan(audio_real[i])) {
                    std::cerr << "WARNING: NaN in audio_real[" << i
                              << "] (demod=" << static_cast<int>(demod) << "), zeroing frame\n";
                    std::fill(audio_real.begin(),
                              audio_real.begin() + audio_fft_size / 2,
                              0.0f);
                    break;
                }
            }

            // Copy the half to add in the next frame
            std::copy(audio_real.begin() + (audio_fft_size / 2), audio_real.end(),
                    audio_real_prev.begin());

            // DC removal
            dc.removeDC(audio_real.data(), audio_fft_size / 2);

            // NOISE GATE - Apply before AGC to work on full dynamic range
            noise_gate.process(audio_real.data(), audio_fft_size / 2);

            // AGC (conditional — can be disabled).  AM: carrier-referenced
            // (no breathing in pauses), see AGC::process_carrier.
            if (agc_on) {
                std::scoped_lock lk(agc_mtx_);
                if (demod == AM) {
                    agc.process_carrier(audio_real.data(), nullptr, audio_fft_size / 2, am_carrier, am_noise, am_presence);
                    const bool jump = am_jump_step_locked();
                    am_jump_guard(audio_real.data(), nullptr, audio_fft_size / 2, jump, am_presence);
                } else if (demod == FM) {
                    // FM: the discriminator's level is set by the deviation,
                    // not the signal strength, so the "carrier" is a fixed
                    // reference -- 3.5 kHz deviation peaks where AM's 100 %
                    // modulation does; +-5 kHz stays under the limiter.  A
                    // fixed gain: no pumping in pauses, like AM (2026-11-26).
                    const float fm_ref = (float)(2.0 * M_PI * 3500.0 / audio_rate);
                    agc.process_carrier(audio_real.data(), nullptr, audio_fft_size / 2, fm_ref);
                } else {
                    agc.process(audio_real.data(), audio_fft_size / 2);
                }
            }

            // Quantize into 16 bit audio to save bandwidth.
            // Mono boost — mono AM should be louder than stereo (30% boost).
            const float mono_boost = 1.5f;
            // out_scale (see signal.h): only with the AGC on -- without it a
            // strong station is already near full scale -- and only on FLAC,
            // whose packets each hold exactly this frame (blocksize = frame),
            // so the label can never land on another frame's samples.
            int scale = 1;
            if (agc_on && base_audio_compression != AUDIO_KIWI_PCM) {
                std::scoped_lock lk(encoder_mtx_);
                if (encoder && encoder->codec() == "flac")
                    scale = out_scale.load(std::memory_order_relaxed);
            }
            dsp_float_to_int16(audio_real.data(), audio_real_int16.data(),
                            static_cast<int>(65536 / 2 * mono_boost) * scale, audio_fft_size / 2);


            // Set audio details with mono channel count
            // Encode audio and send it off
            {
                std::scoped_lock lk(encoder_mtx_);
                encoder->set_data(frame_num, audio_l, audio_mid, audio_r,
                                average_power, out_channels,
                                sam_locked.load(std::memory_order_relaxed),
                                sam_offset_hz.load(std::memory_order_relaxed),
                                sam_quality.load(std::memory_order_relaxed));
                if (demod == AM && am_presence < 90.0f) encoder->set_cnr(am_presence);
                if (encoder->codec() == "flac") {
                    encoder->set_scale(scale);
                } else if (scale > 1) {
                    // The encoder was swapped (C-QUAM -> Opus) since the
                    // scale was chosen: this frame goes out unlabelled, so
                    // back to the legacy level.
                    for (int i = 0; i < audio_fft_size / 2; i++)
                        audio_real_int16[i] /= scale;
                }
                encoder->process(audio_real_int16.data(), audio_fft_size / 2);
            }
        }

        // Ensure monitoring thread is running
        ensure_audio_monitor_thread_runs();

        // Convert bytes to bits and add to the total_bits_sent
        size_t bits_sent = static_cast<size_t>(audio_fft_size / 2)
                         * static_cast<size_t>(out_channels)
                         * 16; // frames * channels * 16 bits
        total_audio_bits_sent.fetch_add(bits_sent, std::memory_order_relaxed);

        // Increment the frame number
        frame_num++;
    } catch (const std::exception &exc) {
        // std::cout << "client disconnect" << std::endl;
    }
}

void AudioClient::on_window_message(int new_l, std::optional<double> &m,
                                    int new_r, std::optional<int> &) {
    if (!m.has_value()) {
        return;
    }
    if (new_l < 0 || new_l >= fft_result_size || new_r < 0 ||
        new_r >= fft_result_size || new_l > new_r) {
        return;
    }
    if (new_r - new_l > max_window_bins()) {   // wider only while wide IQ is offered
        return;
    }
    double new_m = m.value();
    // AM: a jump of more than 2 kHz is a new frequency.  The first audio
    // frame after it still holds the old station's tail (overlapping frames),
    // so for two frames the noise average is not fed, and then the carrier
    // AGC and its noise average start afresh from clean audio (send_audio).
    // Seeded with that tail, the noise average made an empty channel silent
    // for ~1 s and crawl back after.  The audio plays straight through:
    // muting those frames (tried) put a gap in every 9 kHz tuning step.
    // Smaller steps (dragging, nudging) keep their state.
    if (demodulation.load(std::memory_order_relaxed) == AM &&
        std::abs(new_m - audio_mid) * audio_rate / audio_fft_size > 2000.0) {
        am_jump_frames.store(3, std::memory_order_relaxed);
    }
    set_audio_range(new_l, new_m, new_r);
}

// One frame of an AM frequency jump (see on_window_message); after the last
// one the carrier AGC and the noise average start afresh.  The _locked
// variant is for callers that already hold agc_mtx_.
bool AudioClient::am_jump_step_locked() {
    int n = am_jump_frames.load(std::memory_order_relaxed);
    if (n <= 0) return false;
    am_jump_frames.store(n - 1, std::memory_order_relaxed);
    if (n == 1) {
        agc.retune_carrier();
        am_pow_avg = 0.0f;
    }
    return true;
}

bool AudioClient::am_jump_step() {
    std::scoped_lock lk(agc_mtx_);
    return am_jump_step_locked();
}

// Like an analog radio: after an AM frequency jump the sound glides from
// one channel to the next instead of stepping.  For ~0.55 s (16 frames) the
// output level may move at most 2 dB per frame (~35 ms): the splice "puff"
// between empty channels (+6..8 dB for ~75 ms, the old and the new audio
// mixed) is smoothed away, a station glides in over ~0.15-0.2 s and the
// level glides down to the hiss on an empty channel.  Then it lets go.
// Muting the splice (tried) left a gap in every 9 kHz step; the glide alone
// let +6 dB of the puff through (2 dB a frame over three frames), so the
// first frames are also held to the level from before the jump.
void AudioClient::am_jump_guard(float *l, float *r, int n, bool jump, float cnr_db) {
    if (jump && am_smooth_frames < 13) { am_smooth_frames = 16; am_anchor_db = am_out_db; }
    double acc = 0.0;
    for (int i = 0; i < n; i++) {
        acc += (double)l[i] * l[i];
        if (r) acc += (double)r[i] * r[i];
    }
    const float lvl = 10.0f * log10f((float)(acc / (r ? 2 * n : n)) + 1e-30f);
    float s = 1.0f;
    if (am_smooth_frames > 0) {
        am_smooth_frames--;
        float out = std::clamp(lvl, am_out_db - 2.0f, am_out_db + 2.0f);
        // The puff arrives 75-150 ms after the jump (look-ahead, overlapping
        // frames) and a small dip follows it, so for the first 6 frames a
        // channel without a clear station stays within 1.5 dB of the level
        // from before the jump; then it glides.
        if (am_smooth_frames > 10 && cnr_db < 2.0f)
            out = std::clamp(out, am_anchor_db - 1.5f, am_anchor_db + 1.5f);
        s = std::pow(10.0f, (out - lvl) / 20.0f);
        am_out_db = out;
    } else {
        am_out_db = lvl;
    }
    if (s != 1.0f || am_guard_scale != 1.0f) {
        const float step = (s - am_guard_scale) / (float)n;
        float g = am_guard_scale;
        for (int i = 0; i < n; i++) {
            g += step;
            l[i] *= g;
            if (r) r[i] *= g;
        }
    }
    am_guard_scale = s;
}

void AudioClient::on_demodulation_message(std::string &demodulation) {
    // debounce_last_change and debounce_mutex were previously static locals,
    // meaning they were SHARED across all AudioClient instances. One user changing
    // mode would block all other users from changing mode for 100ms.
    // Now they are per-instance members (added to AudioClient in signal.h).
    {
        std::lock_guard<std::mutex> lock(debounce_mutex);
        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            now - debounce_last_change).count();
        if (elapsed < 100) {
            return;
        }
        debounce_last_change = now;
    }

    // Leaving IQ ends a wide IQ first, so its slot is free again before the
    // branch below swaps the encoder back to 12 kHz.
    if (demodulation != "IQ" && iq_scale.load() > 1) {
        std::scoped_lock lk(encoder_mtx_);
        release_wide_locked();
    }

    // Update the demodulation type, including AM-S (C-QUAM)
    if (demodulation == "USB") {
        this->demodulation = USB;
        set_am_stereo(false);
    } else if (demodulation == "LSB") {
        this->demodulation = LSB;
        set_am_stereo(false);
    } else if (demodulation == "AM") {
        this->demodulation = AM;
        set_am_stereo(false);
        sam_enabled.store(true, std::memory_order_relaxed);   // synchronous (SAM)
    } else if (demodulation == "AM-ENV") {
        // Plain envelope AM (non-synchronous) — AM button toggled off SAM.
        this->demodulation = AM;
        set_am_stereo(false);
        sam_enabled.store(false, std::memory_order_relaxed);  // envelope detector
    } else if (demodulation == "AM-S") {
        // C-QUAM AM Stereo
        this->demodulation = AM;
        set_am_stereo(true);
        sam_enabled.store(true, std::memory_order_relaxed);
    } else if (demodulation == "FM") {
        this->demodulation = FM;
        set_am_stereo(false);
    } else if (demodulation == "IQ") {
        // Raw zero-IF I/Q. The DRM helper's tap gets it on its pinned raw PCM
        // codec; a listener gets it when [server] iq allows, always on stereo
        // FLAC -- lossless, as I/Q must be: Opus would wreck the phase between
        // the two channels, which is the whole content of the stream.
        const bool tap = is_internal_tap.load(std::memory_order_acquire) &&
                         codec_pinned_pcm.load();
        if (!tap && !g_public_iq_enabled.load(std::memory_order_relaxed)) return;
        set_am_stereo(false);
        if (!tap) {
            // Stereo encoder first, mode second: for the frame in between, the
            // mono branch reads half of what the stereo encoder expects, which
            // audio_real_int16 (sized 2 x audio_fft_size) covers.
            if (iq_wanted > 1) prepare_wide(iq_wanted);
            std::scoped_lock lk(encoder_mtx_);
            if (encoder) {
                encoder->finish_encoder();
                encoder = make_audio_encoder(AUDIO_FLAC, 2);
                iq_scale = 1;
                // The width this listener asked for (24 / 48 kHz), if any.
                if (iq_wanted > 1) apply_iq_scale_locked(iq_wanted);
            }
        }
        iq_gain = 0.0f;
        iq_rms = 0.0f;
        iq_noise = 0.0f;
        this->demodulation = IQ;
    }

    // Reset AGC when changing demodulation modes
    {
        std::scoped_lock lk(agc_mtx_);
        this->agc.reset();

        // Mode-dependent AGC profile
        if (this->demodulation == AM) {
            if (am_stereo) {
                this->agc.configureForQUAM();
            } else {
                this->agc.configureForAM();
            }
        } else {
            // USB, LSB, CW (if ever added) and FM
            this->agc.configureForSSB();
        }
    }

    // Reset SAM PLL when switching to AM mode
    if (this->demodulation == AM) {
        auto sam = get_sam(this, audio_rate);
        sam->reset();
    }

    // Reset noise gate when changing modes
    this->noise_gate.reset();
}

// ============================================================================
// MESSAGE HANDLERS
// ============================================================================

void AudioClient::on_noise_gate_enable_message(bool enabled) {
    noise_gate.set_enabled(enabled);
}

void AudioClient::on_noise_gate_preset_message(std::string &preset) {
    noise_gate.set_preset(preset);
}

void AudioClient::on_agc_enable_message(bool enabled) {
    agc_enabled = enabled;
}

void AudioClient::on_agc_speed_message(int speed) {
    std::scoped_lock lk(agc_mtx_);
    agc.setTrxSpeed(speed);
}

void AudioClient::on_audio_scale_message(int scale) {
    // A power of two, 1..16 (rounded down): 16 puts the AGC's peaks at
    // -32 dBFS, so every allowed value leaves room. The page asks for 8
    // (2026-11-13): ~48 dB carried SNR, above any real HF signal, for
    // ~40 % less extra FLAC bitrate than 16.
    int s = 1;
    while (s * 2 <= std::min(scale, 16)) s *= 2;
    out_scale.store(s, std::memory_order_relaxed);
}

void AudioClient::on_identity_message(std::string &name) {
    std::string n = clean_listener_name(name);
    std::scoped_lock lk(identity_mtx_);
    listener_name_ = std::move(n);
}

std::string AudioClient::get_listener_name() {
    std::scoped_lock lk(identity_mtx_);
    return listener_name_;
}

void AudioClient::on_decoder_message(std::string &name) {
    // A short label from the page's own list; anything else is dropped, so
    // the result is safe inside a JSON string and in any page that shows it.
    std::string n;
    for (unsigned char c : name) {
        if (n.size() >= 12) break;
        if (std::isalnum(c) || c == ' ' || c == '-' || c == '+' || c == '/') n += static_cast<char>(c);
    }
    {
        std::scoped_lock lk(identity_mtx_);
        if (decoder_name_ == n) return;
        decoder_name_ = std::move(n);
    }
    // Log it like a retune, so the statistics page sees which decoder ran.
    if (closed.load()) return;
    sender.broadcast_signal_changes(unique_id, l, audio_mid, r, ip_address,
                                    is_internal_tap.load(std::memory_order_acquire));
}

std::string AudioClient::get_decoder_name() {
    std::scoped_lock lk(identity_mtx_);
    return decoder_name_;
}

void AudioClient::on_diversity_message(std::string &type, std::string &host) {
    // Same filtering idea as the decoder label: only characters a source type
    // or a host[:port] can hold, so the result is safe inside a JSON string.
    std::string t, h;
    for (unsigned char c : type) {
        if (t.size() >= 8) break;
        if (std::isalnum(c)) t += static_cast<char>(c);
    }
    for (unsigned char c : host) {
        if (h.size() >= 64) break;
        if (std::isalnum(c) || c == '.' || c == '-' || c == ':' || c == '_' || c == '[' || c == ']')
            h += static_cast<char>(c);
    }
    std::scoped_lock lk(identity_mtx_);
    diversity_ = (t.empty() || h.empty()) ? std::string() : t + " " + h;
}

std::string AudioClient::get_diversity() {
    std::scoped_lock lk(identity_mtx_);
    return diversity_;
}

void AudioClient::on_codec_caps_message(bool opus_supported) {
    // Remember whether the browser can decode Opus.  If C-QUAM is already
    // active when this arrives, re-run the codec selection so a no-Opus client
    // is moved onto FLAC immediately (set_am_stereo is a no-op-safe rebuild).
    const bool changed = client_opus_ok.exchange(opus_supported) != opus_supported;
    if (changed && am_stereo.load(std::memory_order_relaxed)) {
        set_am_stereo(true);
    }
}

// ============================================================================

void AudioClient::on_close() {
    // Guard: close and fail handlers can both fire (e.g. websocketpp sends
    // close then fail on an unclean disconnect).  Only the first call does work.
    if (closed.exchange(true)) return;
    {
        std::scoped_lock lk(encoder_mtx_);
        release_wide_locked();
    }

    // FIX: Log BEFORE erasing from signal_slices.
    // append_user_log looks up the client in signal_slices to fetch ip / geo /
    // mode / duration_s.  The previous order (erase → broadcast) meant the
    // lookup always failed → all disconnect events had empty ip/geo and zero
    // duration.  Reversing the order keeps the client visible for the lookup.
    sender.broadcast_signal_changes(unique_id, -1, -1, -1, ip_address,
                                    is_internal_tap.load(std::memory_order_acquire));

    {
        std::scoped_lock lk(signal_slice_mtx);
        signal_slices.erase(it);
    }

    // Guard cleanup_sam so the destructor doesn't erase an already-absent key.
    if (!sam_cleaned.exchange(true)) {
        cleanup_sam(this);
    }
}

AudioClient::~AudioClient() {
    {
        std::scoped_lock lk(encoder_mtx_);
        release_wide_locked();      // in case on_close() never ran
    }
    for (auto &w : wide_)
        if (w.plan) { std::scoped_lock lg(fftwf_planner_mutex); fftwf_destroy_plan(w.plan); }
    fftwf_destroy_plan(p_real);
    fftwf_destroy_plan(p_real_h);
    fftwf_destroy_plan(p_complex_carrier);
    fftwf_destroy_plan(p_complex);
#ifdef HAS_LIQUID
    nco_crcf_destroy(mixer);
#endif

    // Only cleanup if on_close() wasn't already called (e.g. abnormal disconnect)
    if (!sam_cleaned.exchange(true)) {
        cleanup_sam(this);
    }
}