#include "audioprocessing.h"
#include <cmath>
#include <algorithm>
#include <mutex>

// Local mutex for FFTW thread safety in audioprocessing.
// This avoids dependency on fft.h and provides thread-safe FFTW plan operations.
namespace {
    std::mutex g_audioprocessing_fftw_mutex;

    // AGC release is intentionally slower than attack to give the classic
    // "fast attack, soft release" receiver character.  The base releaseTimeMs
    // passed to the constructor is multiplied by this factor so the design
    // intent is explicit rather than hidden inside a unit-conversion constant.
    constexpr float kReleaseStretch = 5.0f;
}


AGC::AGC(float desiredLevel, float attackTimeMs, float releaseTimeMs, float lookAheadTimeMs, float sr)
    : desired_level(desiredLevel), sample_rate(sr) {

    // Look-ahead buffer in samples
    look_ahead_samples = static_cast<size_t>(lookAheadTimeMs * sample_rate / 1000.0f);

    // Attack/release time constants (per-sample coefficients).
    // Both use 0.001f to convert milliseconds → seconds correctly.
    // Release is additionally stretched by kReleaseStretch so it recovers
    // slowly after a signal drop, giving smooth "breathe-out" behaviour
    // without coupling the design choice to a unit-conversion mistake.
    attack_coeff  = 1.0f - std::exp(-1.0f / (attackTimeMs  * 0.001f * sample_rate));
    release_coeff = 1.0f - std::exp(-1.0f / (releaseTimeMs * 0.001f * sample_rate * kReleaseStretch));

    // Multiple gain stages (RF, IF1, IF2, IF3, Audio) – kept for future use
    gains.resize(5, 1.0f);

    // Limit how loud AGC can go.
    // Effective max linear gain = max_gain × 0.01f (output scale applied in process()).
    // 1000 × 0.01 = 10× (+20 dB).
    max_gain = 1000.0f;

    // Dual time constant (fast branch, common to all modes)
    fast_attack_coeff = 1.0f - std::exp(-1.0f / (0.003f * sample_rate)); // ~3 ms


    // ▼ Default profile: SSB / CW (more agile speech AGC)
    configureForSSB();
    // ▲ Caller can later call configureForAM() / configureForQUAM() by mode

    // Initialize Noise Blanker parameters
    nb_enabled = false;
    nb_fft_size = 2048; // Profile 1 Audio.js
    nb_overlap = 1536;
    nb_average_windows = 32;
    nb_threshold = 0.140f;

    // Additional NB parameters (from header).
    // Note: nb_threshold_factor duplicates nb_threshold — nb_threshold is the
    // authoritative value used in applyNoiseBlanker(). nb_threshold_factor is
    // retained for ABI compatibility but should be considered deprecated.
    nb_window_size = 2048;
    nb_threshold_factor = nb_threshold;
    nb_smoothing_factor = 0.1f;

    nb_buffer.resize(nb_fft_size);
    nb_spectrum_history.resize(nb_average_windows, std::vector<float>(nb_fft_size / 2 + 1));
    nb_spectrum_average.resize(nb_fft_size / 2 + 1);
    nb_history_index = 0;

    // Allocate FFTW memory
    nb_fft_in  = fftwf_alloc_complex(nb_fft_size);
    nb_fft_out = fftwf_alloc_complex(nb_fft_size);

    // Create FFTW plans with mutex protection for thread safety.
    // FFTW planner is NOT thread-safe; protect all plan operations.
    {
        std::scoped_lock lock(g_audioprocessing_fftw_mutex);
        nb_fft_plan  = fftwf_plan_dft_1d(nb_fft_size, nb_fft_in,  nb_fft_out, FFTW_FORWARD,  FFTW_ESTIMATE);
        nb_ifft_plan = fftwf_plan_dft_1d(nb_fft_size, nb_fft_out, nb_fft_in,  FFTW_BACKWARD, FFTW_ESTIMATE);
    }

    // Validate that FFTW plans were created successfully
    if (!nb_fft_plan || !nb_ifft_plan) {
        std::cerr << "ERROR: Failed to create FFTW plans for AGC Noise Blanker" << std::endl;
        {
            std::scoped_lock lock(g_audioprocessing_fftw_mutex);
            if (nb_fft_plan)  { fftwf_destroy_plan(nb_fft_plan);  nb_fft_plan  = nullptr; }
            if (nb_ifft_plan) { fftwf_destroy_plan(nb_ifft_plan); nb_ifft_plan = nullptr; }
        }
        if (nb_fft_in)  { fftwf_free(nb_fft_in);  nb_fft_in  = nullptr; }
        if (nb_fft_out) { fftwf_free(nb_fft_out); nb_fft_out = nullptr; }
        throw std::runtime_error("FFTW plan creation failed in AGC constructor");
    }

    reset();
}

// Destructor: proper FFTW cleanup with thread safety
AGC::~AGC() {
    {
        std::scoped_lock lock(g_audioprocessing_fftw_mutex);
        if (nb_fft_plan)  { fftwf_destroy_plan(nb_fft_plan);  nb_fft_plan  = nullptr; }
        if (nb_ifft_plan) { fftwf_destroy_plan(nb_ifft_plan); nb_ifft_plan = nullptr; }
    }
    // fftwf_free is thread-safe; no lock needed
    if (nb_fft_in)  { fftwf_free(nb_fft_in);  nb_fft_in  = nullptr; }
    if (nb_fft_out) { fftwf_free(nb_fft_out); nb_fft_out = nullptr; }
}

// --------------------------------------------------------------------------
// Mode-dependent AGC profiles
// --------------------------------------------------------------------------

// SSB / CW: smoother speech handling
void AGC::configureForSSB() {
    hang_time      = static_cast<size_t>(0.40f * sample_rate);  // mild hold; avoids syllable pumping
    am_attack_coeff  = attack_coeff * 0.2f;                     // moderate peak control
    am_release_coeff = release_coeff * 0.20f;                   // gentle gain-up; smoother audio
}

// AM broadcast: very stable level, aggressive control, minimal movement
void AGC::configureForAM() {
    hang_time      = static_cast<size_t>(1.0f * sample_rate);   // 1 second hold
    am_attack_coeff  = attack_coeff * 0.5f;                     // faster peak control
    am_release_coeff = release_coeff * 0.15f;                   // ultra-slow gain-up
}

// C-QUAM stereo: shared gain for both channels to preserve stereo image,
// with loudness kept close to mono AM but cleaner / less "fighty" than original.
void AGC::configureForQUAM() {
    // Timing of the Auto AGC in AM-S (process_linked): gentler than plain AM
    // so music does not pump; Fast/Medium/Slow override it as in every mode.
    hang_time        = static_cast<size_t>(0.45f * sample_rate);
    am_attack_coeff  = attack_coeff * 0.40f;
    am_release_coeff = release_coeff * 0.25f;
}

// --------------------------------------------------------------------------
// Lookahead buffer management
// --------------------------------------------------------------------------

void AGC::push(float sample) {
    lookahead_buffer.push_back(sample);
    while (!lookahead_max.empty() && std::abs(lookahead_max.back()) < std::abs(sample)) {
        lookahead_max.pop_back();
    }
    lookahead_max.push_back(sample);

    if (lookahead_buffer.size() > look_ahead_samples) {
        pop();
    }
}

void AGC::pop() {
    float sample = lookahead_buffer.front();
    lookahead_buffer.pop_front();
    if (!lookahead_max.empty() && sample == lookahead_max.front()) {
        lookahead_max.pop_front();
    }
}

float AGC::max() {
    return lookahead_max.empty() ? 0.0f : std::abs(lookahead_max.front());
}

// --------------------------------------------------------------------------
// Noise Blanker Implementation (overlap-save architecture)
//
// Input blocks stride by nb_overlap and are nb_fft_size wide, so consecutive
// blocks overlap by (nb_fft_size - nb_overlap) samples — correct for
// overlap-save.  Only the LAST nb_overlap samples of each IFFT block are the
// valid, non-aliased output region and are written to processed_buffer.
// Writing the full nb_fft_size output samples per stride would cause later
// blocks to clobber earlier ones in the overlap region.
//
// Spectral processing is Wiener-style: the IFFT output provides a magnitude
// estimate used to derive a reduction factor, which is then applied to the
// original time-domain input sample.  This avoids IFFT ringing in the output
// while still using the spectral estimate for gating decisions.
// --------------------------------------------------------------------------

void AGC::applyNoiseBlanker(std::vector<float>& buffer) {
    if (!nb_enabled.load(std::memory_order_relaxed) || !nb_fft_plan || !nb_ifft_plan) {
        return;
    }

    std::vector<float> processed_buffer(buffer.size(), 0.0f);
    const float norm         = 1.0f / static_cast<float>(nb_fft_size);
    const size_t valid_start = nb_fft_size - nb_overlap; // first valid output index per block

    for (size_t i = 0; i < buffer.size(); i += nb_overlap) {
        // Copy available samples then zero-pad so the FFT never sees stale data.
        size_t copy_size = std::min(nb_fft_size, buffer.size() - i);
        std::copy(buffer.begin() + i, buffer.begin() + i + copy_size, nb_buffer.begin());
        if (copy_size < nb_fft_size) {
            std::fill(nb_buffer.begin() + copy_size, nb_buffer.end(), 0.0f);
        }

        // Load as real-valued complex input (imaginary = 0)
        for (size_t j = 0; j < nb_fft_size; ++j) {
            nb_fft_in[j][0] = nb_buffer[j];
            nb_fft_in[j][1] = 0.0f;
        }
        fftwf_execute(nb_fft_plan);

        // FIX: magnitude_spectrum covers DC through Nyquist inclusive (N/2 + 1 bins).
        // Previously it was sized N/2, causing the Nyquist bin to be read from the
        // wrong index (N/2 - 1, i.e. the bin below Nyquist).
        std::vector<float> magnitude_spectrum(nb_fft_size / 2 + 1);
        for (size_t j = 0; j <= nb_fft_size / 2; ++j) {
            magnitude_spectrum[j] = std::sqrt(nb_fft_out[j][0] * nb_fft_out[j][0] +
                                              nb_fft_out[j][1] * nb_fft_out[j][1]);
        }

        // Incremental running-average update — O(N/2) instead of O(N/2 × W).
        // Subtract the evicted bin, add the new bin.
        for (size_t j = 0; j <= nb_fft_size / 2; ++j) {
            nb_spectrum_average[j] +=
                (magnitude_spectrum[j] - nb_spectrum_history[nb_history_index][j])
                / static_cast<float>(nb_average_windows);
        }
        nb_spectrum_history[nb_history_index] = magnitude_spectrum;
        nb_history_index = (nb_history_index + 1) % nb_average_windows;

        // Derive threshold from average spectral level
        float avg_signal_level = std::accumulate(nb_spectrum_average.begin(),
                                                 nb_spectrum_average.end(), 0.0f)
                                 / static_cast<float>(nb_spectrum_average.size());
        float dynamic_threshold = nb_threshold * avg_signal_level;

        // Scale spectral bins and apply the same scale to the conjugate-symmetric
        // upper half so the IFFT output stays real.
        // DC (j=0) and Nyquist (j=N/2) are self-conjugate — scale once.
        {
            // DC bin
            float ratio0 = magnitude_spectrum[0] / (nb_spectrum_average[0] + 1e-12f);
            float scale0 = ratio0 > 1.0f ? 1.0f / std::sqrt(ratio0) : 1.0f;
            nb_fft_out[0][0] *= scale0;
            nb_fft_out[0][1] *= scale0;

            // Positive + mirrored negative frequencies
            for (size_t j = 1; j < nb_fft_size / 2; ++j) {
                float ratio = magnitude_spectrum[j] / (nb_spectrum_average[j] + 1e-12f);
                float scale = ratio > 1.0f ? 1.0f / std::sqrt(ratio) : 1.0f;
                nb_fft_out[j][0] *= scale;
                nb_fft_out[j][1] *= scale;
                // Mirror to conjugate-symmetric bin
                nb_fft_out[nb_fft_size - j][0] *= scale;
                nb_fft_out[nb_fft_size - j][1] *= scale;
            }

            // FIX: Nyquist bin — use magnitude_spectrum[N/2], not [N/2 - 1].
            // Previously the wrong (sub-Nyquist) bin was used because magnitude_spectrum
            // was only sized N/2 and Nyquist was never computed.
            float ratioN = magnitude_spectrum[nb_fft_size / 2]
                           / (nb_spectrum_average[nb_fft_size / 2] + 1e-12f);
            float scaleN = ratioN > 1.0f ? 1.0f / std::sqrt(ratioN) : 1.0f;
            nb_fft_out[nb_fft_size / 2][0] *= scaleN;
            nb_fft_out[nb_fft_size / 2][1] *= scaleN;
        }

        // Inverse FFT — result lands in nb_fft_in
        fftwf_execute(nb_ifft_plan);

        // FIX: Overlap-save — write only the LAST nb_overlap output samples per block.
        // Previously the full nb_fft_size samples were written per stride of nb_overlap,
        // causing each block to clobber the overlap region written by the previous block.
        // The first valid_start = (nb_fft_size - nb_overlap) output samples per block
        // are discarded; they correspond to the circular-aliased region in overlap-save.
        for (size_t j = valid_start; j < nb_fft_size; ++j) {
            size_t out_idx = i + (j - valid_start);
            if (out_idx >= buffer.size()) break;

            // Normalise IFFT output by 1/N to get true amplitude estimate
            float real_out  = nb_fft_in[j][0] * norm;
            float imag_out  = nb_fft_in[j][1] * norm;
            float magnitude = std::sqrt(real_out * real_out + imag_out * imag_out);

            // Wiener-style gating: reduction factor derived from IFFT magnitude,
            // applied to original input sample to avoid IFFT ringing in output.
            if (magnitude > dynamic_threshold) {
                float reduction_factor = dynamic_threshold / (magnitude + 1e-12f);
                processed_buffer[out_idx] = buffer[out_idx] * reduction_factor;
            } else {
                processed_buffer[out_idx] = buffer[out_idx];
            }
        }
    }

    buffer = processed_buffer;
}

// --------------------------------------------------------------------------
// Main AGC Processing
// --------------------------------------------------------------------------

void AGC::process(float *arr, size_t len) {
    // Copy input buffer so we can run the noise blanker
    std::vector<float> buffer(arr, arr + len);

    // Apply Noise Blanker if enabled (atomic load for thread safety)
    if (nb_enabled.load(std::memory_order_relaxed)) {
        applyNoiseBlanker(buffer);
    }

    // --- TRANSCEIVER-STYLE AGC (Fast / Medium / Slow) ---
    // A classic hang AGC on the look-ahead peak: the envelope jumps up to any
    // new peak within ~2 ms (and, thanks to the look-ahead window, BEFORE that
    // peak reaches the output, so there is no overshoot or click), holds for
    // the hang time while the signal is still there, then decays
    // exponentially (constant dB per second). Gain = target / envelope, capped
    // at the same +20 dB ceiling as the legacy AGC, and the output peak target
    // equals the legacy AGC's (desired_level × 0.01), so switching between
    // Auto and Fast/Medium/Slow keeps the same loudness.
    if (trx_speed != 0) {
        const float target   = desired_level * 0.01f;
        const float max_g    = max_gain * 0.01f;
        const float floor_lv = target / max_g;   // below this, noise is not boosted further
        for (size_t i = 0; i < len; ++i) {
            float current_sample;
            float env;
            if (look_ahead_samples == 0) {
                current_sample = buffer[i];
                env = std::fabs(current_sample);
            } else {
                push(buffer[i]);
                if (lookahead_buffer.size() < look_ahead_samples) { arr[i] = 0.0f; continue; }
                current_sample = lookahead_buffer.front();
                env = max();
            }

            if (trx_level == 0.0f) {
                trx_level = env;   // first sample after a reset: start on the signal
            }
            if (env > trx_level) {
                trx_level += (env - trx_level) * trx_attack_coeff;
                trx_hang_counter = trx_hang_samples;
            } else if (trx_hang_counter > 0) {
                trx_hang_counter--;
            } else {
                trx_level = std::max(env, trx_level * trx_decay_mult);
            }

            const float desired = target / std::max(trx_level, floor_lv);
            // Gain falls fast with the envelope, rises at most as fast as it.
            trx_gain += (desired - trx_gain) * (desired < trx_gain ? 1.0f : trx_gain_coeff);
            arr[i] = current_sample * trx_gain;
        }
        return;
    }

    // --- ZERO-LOOKAHEAD / MINIMUM-LATENCY PATH ---
    if (look_ahead_samples == 0) {
        for (size_t i = 0; i < len; ++i) {
            float sample      = buffer[i];
            float peak_sample = std::fabs(sample);

            float desired_gain = std::min(
                desired_level / (peak_sample + 1e-15f),
                max_gain
            );

            applyProgressiveAGC(desired_gain);

            float total_gain = 1.0f;
            for (float g : gains) {
                total_gain *= g;
            }
            total_gain = std::min(total_gain, max_gain);

            // 0.01f output scale: max_gain 1000 → 10× (+20 dB) effective ceiling
            arr[i] = sample * (total_gain * 0.01f);
        }
        return;
    }

    // --- LOOKAHEAD PATH (adds lookAheadTimeMs latency) ---
    for (size_t i = 0; i < len; ++i) {
        push(buffer[i]);

        if (lookahead_buffer.size() == look_ahead_samples) {
            float current_sample = lookahead_buffer.front();
            float peak_sample    = max();

            float desired_gain = std::min(
                desired_level / (peak_sample + 1e-15f),
                max_gain
            );

            applyProgressiveAGC(desired_gain);

            float total_gain = 1.0f;
            for (float g : gains) {
                total_gain *= g;
            }
            total_gain = std::min(total_gain, max_gain);

            // 0.01f output scale: max_gain 1000 → 10× (+20 dB) effective ceiling
            arr[i] = current_sample * (total_gain * 0.01f);
        } else {
            // Still filling lookahead buffer – mute until full window available
            arr[i] = 0.0f;
        }
    }
}

void AGC::process_carrier(float *left, float *right, size_t len, float carrier,
                          float noise, float cnr_db) {
    // The audio-peak AGC raised the gain in every pause of an AM programme,
    // so the band noise swelled up between words ("breathing").  An AM
    // carrier is steady through pauses and fades with the signal, so a gain
    // of target / carrier keeps the station's own dynamics, stays put in the
    // pauses and still follows QSB.  100 % modulation peaks at the same
    // target as process() (desired_level x 0.01), with its +20 dB ceiling.
    //
    // Between stations, as on a real receiver, the noise is a weak steady
    // hiss: no carrier, no gain riding up (a squelch tried first, 2026-11-26,
    // lifted the noise and pulled it back down over seconds; "not like a
    // natural receiver", "AGC in blank frequencies must not rise").  Stations
    // are regulated by
    // their carrier as before.  carrier = mean envelope, noise = noise rms,
    // cnr_db = passband carrier-to-noise (the server's measure); noise 0
    // (FM) = carrier AGC only.
    if (!left || len == 0) return;
    const float target = desired_level * 0.01f;
    const float max_g  = max_gain * 0.01f;
    const float dt     = static_cast<float>(len) / sample_rate;
    // Carrier up: follow within ~10 ms (no blast).  Carrier down (fade):
    // recover at the listener's AGC speed (Auto/Medium 0.3 s, Fast 0.1 s,
    // Slow 1 s).
    const float tau_rel = trx_speed == 1 ? 0.1f : trx_speed == 3 ? 1.0f : 0.3f;
    const float c = std::max(carrier, 1e-12f);
    if (car_level <= 0.0f) {
        car_level = c;
    } else {
        const float tau = c > car_level ? 0.01f : tau_rel;
        car_level += (1.0f - std::exp(-dt / tau)) * (c - car_level);
    }
    // +2 dB: broadcast audio peaks a little under 100 % on average; this
    // matches the peak AGC's loudness on real stations (1350/729/864 kHz).
    const float car_target = 1.25f * target;
    float g_tgt = car_target / std::max(car_level, car_target / max_g);
    // No usable carrier: the gain that plays the noise (~noise/sqrt2 rms
    // demodulated) as a weak steady hiss, kHiss x target -- about -78 dBFS,
    // 10-14 dB under the stations.  It is set from the measured noise, so
    // it holds from the first frame: nothing rises, nothing moves.  A
    // station (carrier-to-noise >= -0.5 dB) keeps the carrier AGC exactly;
    // from -4 dB down only the hiss gain; in between a blend in dB.  A pure
    // noise ceiling for every station was tried and dropped: it held weak
    // real stations (0..+4 dB) at hiss level.
    // Measured 2026-11-26 at night: empty -21..-22 dB, distant buried
    // carriers (810 kHz, heard as noise) -9..-1, weak real stations ~0..+4,
    // locals ~+20.
    constexpr float kHiss = 0.12f;
    constexpr float kCarOn = -0.5f, kCarOff = -4.0f;
    if (noise > 0.0f) {
        // Station weight, smoothed over ~1 s so a weak station hovering at
        // the threshold drifts instead of flickering between programme and
        // hiss level every half second (612 kHz at night); a clear station
        // (>= +2 dB) is taken at once.  Starts at 0: hiss until shown
        // otherwise, so tuning to an empty channel never puffs up.
        const float w_tgt = std::clamp((cnr_db - kCarOff) / (kCarOn - kCarOff), 0.0f, 1.0f);
        if (cnr_db >= 2.0f) car_w = 1.0f;
        else car_w += (1.0f - std::exp(-dt / 1.0f)) * (w_tgt - car_w);
        if (car_w < 0.999f) {
            const float g_hiss = std::min(kHiss * target / noise, max_g);
            g_tgt = std::exp(car_w * std::log(g_tgt) + (1.0f - car_w) * std::log(g_hiss));
        }
    }
    // Short fade in: the gain may rise at most 120 dB/s (falls stay
    // instant), so after a reset (mode change; it starts 20 dB low) a station
    // comes up over ~0.15 s instead of at once.  40 dB/s was tried first and
    // the user found it far too slow.
    const float g_prev = car_gain > 0.0f ? car_gain : g_tgt * 0.1f;
    {
        const float g_max_up = g_prev * std::pow(10.0f, 120.0f * dt / 20.0f);
        if (g_tgt > g_max_up) g_tgt = g_max_up;
    }
    const float step   = (g_tgt - g_prev) / static_cast<float>(len);   // ramp, no step

    // Peak limiter 6 dB above the target, with the AGC's look-ahead: idle on
    // a normal station (100 % modulation peaks at the target), so it adds no
    // breathing; it only holds down noise/interference that would blast on
    // a weak carrier (1440 kHz at night: +7 dB louder than the peak AGC).
    const float lim     = 2.0f * target;
    const float lim_att = 1.0f - std::exp(-1.0f / (0.002f * sample_rate));
    const float lim_rel = 1.0f - std::exp(-1.0f / (0.3f * sample_rate));
    float g = g_prev;
    for (size_t i = 0; i < len; ++i) {
        g += step;
        const float yl = left[i] * g;
        const float yr = right ? right[i] * g : 0.0f;
        float ol = yl, or_ = yr, peak = std::max(std::fabs(yl), std::fabs(yr));
        if (look_ahead_samples > 0) {
            push(peak);
            dly_l.push_back(yl);
            dly_r.push_back(yr);
            if (dly_l.size() > look_ahead_samples) { dly_l.pop_front(); dly_r.pop_front(); }
            if (lookahead_buffer.size() < look_ahead_samples) {
                left[i] = 0.0f;
                if (right) right[i] = 0.0f;
                continue;
            }
            ol = dly_l.front();
            or_ = dly_r.front();
            peak = max();
        }
        const float want = peak > lim ? lim / peak : 1.0f;
        lim_gain += (want < lim_gain ? lim_att : lim_rel) * (want - lim_gain);
        left[i] = ol * lim_gain;
        if (right) right[i] = or_ * lim_gain;
    }
    car_gain = g_tgt;
}

void AGC::retune_carrier() {
    // Forget the old frequency's carrier (its level decayed only slowly, so
    // the hiss of an empty channel crawled back over ~2 s).  The applied gain
    // is kept and moves on at process_carrier's rate.  Scaling it down here
    // as well (tried) left a strong station's low gain 20 dB lower still:
    // silence, then a slow crawl.
    car_level = 0.0f;
    car_w     = 0.0f;
}

void AGC::process_linked(float *left, float *right, size_t len) {
    // C-QUAM stereo. The previous stereo AGC (average level, gain clamped to
    // 0.25..9) regulated over too small a range: measured on 16 MW stations
    // 2026-11-25, AM-S followed the signal strength from -59 to -104 dBFS
    // while AM held -70 dBFS on all of them. This runs process()'s algorithm
    // unchanged on the detector d = max(|L|,|R|), so AM-S levels like AM on
    // every station, Fast/Medium/Slow included, and one gain keeps the image.
    if (!left || !right || len == 0) return;

    auto delay = [this](float l, float r, float &ol, float &or_) -> bool {
        // Returns false while the look-ahead window is still filling.
        dly_l.push_back(l);
        dly_r.push_back(r);
        if (dly_l.size() > look_ahead_samples) { dly_l.pop_front(); dly_r.pop_front(); }
        if (lookahead_buffer.size() < look_ahead_samples) return false;
        ol = dly_l.front();
        or_ = dly_r.front();
        return true;
    };

    if (trx_speed != 0) {
        const float target   = desired_level * 0.01f;
        const float max_g    = max_gain * 0.01f;
        const float floor_lv = target / max_g;
        for (size_t i = 0; i < len; ++i) {
            const float d = std::max(std::fabs(left[i]), std::fabs(right[i]));
            float cl, cr, env;
            if (look_ahead_samples == 0) {
                cl = left[i]; cr = right[i]; env = d;
            } else {
                push(d);
                if (!delay(left[i], right[i], cl, cr)) { left[i] = right[i] = 0.0f; continue; }
                env = max();
            }
            if (trx_level == 0.0f) trx_level = env;
            if (env > trx_level) {
                trx_level += (env - trx_level) * trx_attack_coeff;
                trx_hang_counter = trx_hang_samples;
            } else if (trx_hang_counter > 0) {
                trx_hang_counter--;
            } else {
                trx_level = std::max(env, trx_level * trx_decay_mult);
            }
            const float desired = target / std::max(trx_level, floor_lv);
            trx_gain += (desired - trx_gain) * (desired < trx_gain ? 1.0f : trx_gain_coeff);
            left[i]  = cl * trx_gain;
            right[i] = cr * trx_gain;
        }
        return;
    }

    for (size_t i = 0; i < len; ++i) {
        const float d = std::max(std::fabs(left[i]), std::fabs(right[i]));
        float cl, cr, peak;
        if (look_ahead_samples == 0) {
            cl = left[i]; cr = right[i]; peak = d;
        } else {
            push(d);
            if (!delay(left[i], right[i], cl, cr)) { left[i] = right[i] = 0.0f; continue; }
            peak = max();
        }
        const float desired_gain = std::min(desired_level / (peak + 1e-15f), max_gain);
        applyProgressiveAGC(desired_gain);
        float total_gain = 1.0f;
        for (float g : gains) total_gain *= g;
        total_gain = std::min(total_gain, max_gain);
        const float g = total_gain * 0.01f;
        left[i]  = cl * g;
        right[i] = cr * g;
    }
}

// --------------------------------------------------------------------------
// Progressive Multi-Stage AGC
// --------------------------------------------------------------------------

void AGC::applyProgressiveAGC(float desired_gain) {
    // Decrement hang_counter ONCE per call, outside the stage loop.
    // (A previous version decremented once per stage — 5× too fast.)
    if (hang_counter > 0) {
        hang_counter--;
    }

    for (size_t i = 0; i < gains.size(); ++i) {
        float stage_desired_gain = std::min(std::pow(desired_gain, 1.0f / gains.size()), max_gain);

        // Dual time constant: fast branch dominates attack, slow branch dominates release
        float fast_gain = gains[i] * (1.0f - fast_attack_coeff) + stage_desired_gain * fast_attack_coeff;

        if (stage_desired_gain < gains[i]) {
            // Signal at/above the current level: attack, and (re-)arm the hang
            // so the gain is held through the next gap (syllable, fade).
            // Attack is never blocked -- an earlier version tested this the
            // other way round and froze the gain high on a sudden strong signal.
            hang_counter = hang_time;
            float slow_gain = gains[i] * (1.0f - am_attack_coeff) + stage_desired_gain * am_attack_coeff;
            gains[i] = std::min(fast_gain, slow_gain);
        } else if (hang_counter == 0) {
            float slow_gain = gains[i] * (1.0f - am_release_coeff) + stage_desired_gain * am_release_coeff;
            gains[i] = std::min(fast_gain, slow_gain);
        }
        // else: hang active -- hold the current gain, suppress release
    }
}

// Icom-style timings: Fast = no hang, 0.3 s decay; Medium = 0.25 s hang,
// 1.2 s decay; Slow = 1 s hang, 3 s decay (decay = time to recover 40 dB). Attack is ~2 ms in all three
// (the look-ahead window already lets the gain drop before a peak arrives).
void AGC::setTrxSpeed(int speed) {
    const int new_speed = (speed >= 1 && speed <= 3) ? speed : 0;
    if (new_speed != trx_speed) trx_level = 0.0f;   // re-acquire on the current signal
    trx_speed = new_speed;
    float hang_s = 0.0f, decay_s = 0.3f;
    if (trx_speed == 2) { hang_s = 0.25f; decay_s = 1.2f; }
    if (trx_speed == 3) { hang_s = 1.0f;  decay_s = 3.0f; }
    trx_attack_coeff = 1.0f - std::exp(-1.0f / (0.002f * sample_rate));
    // decay_s = time to recover 40 dB once the hang has expired (how rigs
    // quote it), i.e. an exponential with time constant decay_s / ln(100).
    trx_decay_mult   = std::exp(-std::log(100.0f) / (decay_s * sample_rate));
    trx_hang_samples = static_cast<size_t>(hang_s * sample_rate);
    trx_gain_coeff   = 1.0f - std::exp(-1.0f / (0.005f * sample_rate));
}

void AGC::reset() {
    trx_level = 0.0f;
    trx_hang_counter = 0;
    trx_gain = 1.0f;
    std::fill(gains.begin(), gains.end(), 1.0f);
    lookahead_buffer.clear();
    lookahead_max.clear();
    hang_counter = 0;
    dly_l.clear();
    dly_r.clear();
    car_level = 0.0f;
    car_gain  = 0.0f;
    lim_gain  = 1.0f;
    car_w     = 0.0f;
}