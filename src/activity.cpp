// activity.cpp — see activity.h. Port of detector.mjs (phase 0 harness in
// ~/sdr-shots/scripts/activity). Thresholds are in dB and Hz, so they hold at
// any resolution; the detector picks the downsample level nearest ~57 Hz per
// point, which is what they were tuned on (RX888 at 60 Msps, level 2).
//
// -Ofast build: no NaN/inf anywhere. Powers come from a lookup table of the
// int8 waterfall values (always > 0), so every log10 argument is positive.
#include "activity.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <iostream>
#include <mutex>
#include <thread>

namespace {

// ---- tuning (see detector.mjs DEFAULTS) -----------------------------------
constexpr double WIN_S = 2.0;
constexpr double OCC_DB = 6.0, OCC_MIN = 0.08, GAP_HZ = 350;
constexpr double FLOOR_BLOCK_HZ = 6000, FLOOR_PCT = 0.2;
constexpr double VOICE_MIN_HZ = 1600, VOICE_MAX_HZ = 3600;
constexpr double VOICE_STD_DB = 2.0, VOICE_FILL = 0.6, CARRIER_DB = 10;
constexpr double WIDE_STD_DB = 1.5, COMB_DB = 3.5, SPLIT_DB = 4;
// A wide run loses its outer edges below CORE_DB under its strong level
// (splatter tails), before and after the split -- see trim_edges.
constexpr double CORE_DB = 15;
constexpr double MIN_SNR_DB = 10, CW_MAX_HZ = 500, CW_STD_DB = 4, NARROW_HZ = 300;
constexpr int CW_TRANS = 3;
// A CW signal puts nearly all its power within one point of its peak (real
// CW on 20 m: 0.98-1.0). The few hundred Hz of a weak SSB voice that clear
// the noise switch on and off with the syllables like keying, but spread
// (0.59-0.84) -- 7160 kHz LSB was marked CW before this.
constexpr double CW_CONC = 0.9;
// Slow pass for weak SSB voice: the 2 s averages of the last LONG_N ticks
// (~9 s) make a 2 kHz hump of 1 dB stand ~15 sigma clear of the noise.
// 7160 kHz LSB at 1-5 dB was invisible to the 2 s pass (10 dB minimum).
constexpr int LONG_N = 8;
constexpr double WEAK_DB = 0.6;        // hump over its surroundings (300 Hz-smoothed)
constexpr double WEAK_LEAN = 0.08;     // energy centroid this far off the middle
constexpr double WEAK_VAR_DB = 0.35;   // band power must move between ticks (speech)
constexpr int CONFIRM_N = 3, CONFIRM_OF = 5;
constexpr double HOLD_S = 60, CARRIER_MIN_S = 600, MATCH_HZ = 1500;
constexpr double SSB_MERGE_HZ = 1500;   // two SSB stations can't share less
constexpr double TARGET_HZ_PER_PT = 57.0;

enum Kind { K_NONE = 0, K_VOICE, K_CW, K_DIG };

struct Cand {
    double lo, hi, width, snr, fill, comb, stdDb, pkStdDb, carrier, pkHz, cen, onFrac, conc;
    int trans;
    Kind kind;
};

struct Track {
    int id = 0;
    double hz = 0, lo = 0, hi = 0, snr = 0, reach = 0;
    double sbScore = 0;   // > 0 LSB, < 0 USB: running vote, so the sideband can't flip each tick
    double votes[4] = {0, 0, 0, 0};
    Kind kind = K_NONE;
    std::vector<int> hist;
    double first = 0, last = -1, onSince = 0;
    bool confirmed = false;
};

struct Segment {
    int64_t f0, f1;
    double hz0;          // frequency of point 0
    int off;             // first point inside the level buffer
    int n;               // points
    bool lsb;            // band convention for voice
    std::vector<int8_t> ring;   // W rows of n
    std::vector<Track> tracks;
    // slow pass: the last LONG_N two-second averages (linear power), a ring
    std::vector<std::vector<float>> longHist;
    int longHead = 0, longFill = 0;
};

std::atomic<bool> g_enabled{false};
std::atomic<bool> g_run{false};
std::mutex g_feed_mtx;          // ring + head/filled
std::mutex g_json_mtx;
std::string g_json;
std::thread g_thread;
std::vector<Segment> g_segs;
int g_W = 28, g_head = 0, g_filled = 0;
size_t g_level_offset = 0;
double g_hz_pt = 57;
std::chrono::steady_clock::time_point g_last_feed;
float g_pw[256];                // 10^(q*0.5/10) for q = -128..127
int g_next_id = 1;

inline float pw(int8_t q) { return g_pw[(int)q + 128]; }

// The amateur allocations (IARU R1 edges; a wider allocation elsewhere just
// means a slightly shorter scan). Above 30 MHz only the SSB/CW parts.
const std::vector<std::pair<int64_t, int64_t>> DEFAULT_BANDS = {
    {1810000, 2000000},   {3500000, 3800000},   {5351500, 5366500},
    {7000000, 7200000},   {10100000, 10150000}, {14000000, 14350000},
    {18068000, 18168000}, {21000000, 21450000}, {24890000, 24990000},
    {28000000, 29700000}, {50000000, 50500000}, {144000000, 144400000},
    {432000000, 432400000},
};

// ---- one segment, one tick ------------------------------------------------
struct Work {
    std::vector<float> avgDb, floorDb, occ, occS, sm;
};

void noise_floor_of(const std::vector<float> &in, std::vector<float> &out, int n) {
    const int blk = std::max(16, (int)std::lround(FLOOR_BLOCK_HZ / g_hz_pt));
    const int nb = (n + blk - 1) / blk;
    std::vector<float> bv(nb), tmp;
    for (int b = 0; b < nb; b++) {
        tmp.assign(in.begin() + b * blk, in.begin() + std::min(n, (b + 1) * blk));
        size_t k = (size_t)(tmp.size() * FLOOR_PCT);
        std::nth_element(tmp.begin(), tmp.begin() + k, tmp.end());
        bv[b] = tmp[k];
    }
    std::vector<float> bm(nb);
    for (int b = 0; b < nb; b++)
        bm[b] = std::min({bv[b], bv[std::max(0, b - 1)] + 1.5f, bv[std::min(nb - 1, b + 1)] + 1.5f});
    out.resize(n);
    for (int i = 0; i < n; i++) {
        double x = (double)i / blk - 0.5;
        int b = std::max(0, std::min(nb - 1, (int)std::floor(x)));
        int b2 = std::min(nb - 1, b + 1);
        double f = std::max(0.0, std::min(1.0, x - b));
        out[i] = (float)(bm[b] * (1 - f) + bm[b2] * f);
    }
}
void noise_floor(const Segment &s, Work &w) { noise_floor_of(w.avgDb, w.floorDb, s.n); }

Cand features(const Segment &s, const int8_t *ring, int head, int a, int e, const Work &w) {
    const int W = g_W, n = s.n;
    Cand c{};
    c.width = (e - a + 1) * g_hz_pt;
    std::vector<float> exc;
    exc.reserve(e - a + 1);
    int on = 0;
    double eSum = 0, eCen = 0;
    for (int i = a; i <= e; i++) {
        float x = w.avgDb[i] - w.floorDb[i];
        exc.push_back(x);
        if (w.occ[i] >= OCC_MIN) on++;
        double p = std::pow(10.0, std::max(0.0f, x) / 10.0) - 1;
        eSum += p;
        eCen += p * (i - a);
    }
    const int m = (int)exc.size();
    const int hw = std::max(2, (int)std::lround(175 / g_hz_pt));
    double comb = 0;
    for (int j = 0; j < m; j++) {
        double s2 = 0;
        int c2 = 0;
        for (int k = std::max(0, j - hw); k <= std::min(m - 1, j + hw); k++) { s2 += exc[k]; c2++; }
        comb += std::fabs(exc[j] - s2 / c2);
    }
    comb /= m;
    std::vector<float> sorted = exc;
    std::sort(sorted.begin(), sorted.end());
    double med = sorted[m / 2];
    int pk = a;
    float pkv = -1e9f;
    for (int i = a; i <= e; i++)
        if (w.avgDb[i] - w.floorDb[i] > pkv) { pkv = w.avgDb[i] - w.floorDb[i]; pk = i; }
    // band power per frame (dB) and the peak point per frame (dB), time order
    double bS = 0, bS2 = 0, pS = 0, pS2 = 0;
    int onN = 0, trans = 0, prev = -1;
    for (int j = 0; j < W; j++) {
        const int8_t *r = ring + (size_t)((head + j) % W) * n;
        double sum = 0;
        for (int i = a; i <= e; i++) sum += pw(r[i]);
        double bp = 10 * std::log10(sum);
        double pp = r[pk] * 0.5;
        bS += bp; bS2 += bp * bp; pS += pp; pS2 += pp * pp;
        int isOn = pp - w.floorDb[pk] > OCC_DB;
        onN += isOn;
        if (prev == 1 && !isOn) trans++;
        prev = isOn;
    }
    // concentration: share of the excess power within ±1 point of the peak
    double cAll = 0, cPk = 0;
    for (int i = a; i <= e; i++) {
        const double p = std::pow(10.0, std::max(0.0f, w.avgDb[i] - w.floorDb[i]) / 10.0) - 1;
        cAll += p;
        if (std::abs(i - pk) <= 1) cPk += p;
    }
    c.conc = cAll > 0 ? cPk / cAll : 0;
    auto sd = [W](double s1, double s2) { double mm = s1 / W; return std::sqrt(std::max(0.0, s2 / W - mm * mm)); };
    c.lo = s.hz0 + a * g_hz_pt;
    c.hi = s.hz0 + (e + 1) * g_hz_pt;
    c.snr = sorted[(size_t)(m * 0.9)];
    c.fill = (double)on / m;
    c.comb = comb;
    c.stdDb = sd(bS, bS2);
    c.pkStdDb = sd(pS, pS2);
    c.carrier = pkv - med;
    c.pkHz = s.hz0 + (pk + 0.5) * g_hz_pt;
    // energy centroid across the core, 0 = bottom edge, 1 = top edge. Speech
    // energy sits in the low audio, i.e. next to the suppressed carrier.
    c.cen = (eSum > 0 && e > a) ? eCen / eSum / (e - a) : 0.5;
    c.onFrac = (double)onN / W;
    c.trans = trans;
    return c;
}

Kind classify(const Cand &c) {
    if (c.snr < MIN_SNR_DB) return K_NONE;
    if (c.width <= CW_MAX_HZ && c.trans >= CW_TRANS && c.pkStdDb >= CW_STD_DB &&
        c.onFrac >= 0.15 && c.onFrac <= 0.95 && c.conc >= CW_CONC)
        return K_CW;
    if (c.width <= NARROW_HZ) return c.onFrac >= 0.9 ? K_DIG : K_NONE;
    if (c.width < VOICE_MIN_HZ) return (c.comb >= COMB_DB || c.stdDb < WIDE_STD_DB) ? K_DIG : K_NONE;
    if (c.comb >= COMB_DB) return K_DIG;
    // wider than one SSB channel: radar, wideband noise or two signals merged
    if (c.width > VOICE_MAX_HZ) return K_NONE;
    if (c.carrier >= CARRIER_DB && c.pkStdDb < 2.5) return K_NONE;
    if (c.stdDb < WIDE_STD_DB) return K_DIG;
    if (c.stdDb >= VOICE_STD_DB && c.fill >= VOICE_FILL) return K_VOICE;
    return K_NONE;
}

// Slow pass: weak SSB voice in the ~9 s average. A hump 1.6-3.6 kHz wide,
// WEAK_DB up, leaning to one edge (speech energy sits next to the carrier)
// and moving from tick to tick (speech, not a steady carrier or noise bump),
// where the 2 s pass saw nothing of 10 dB or more.
void weak_voice(Segment &s, const std::vector<std::pair<double, double>> &seen,
                std::vector<Cand> &cands) {
    if (s.longFill < LONG_N) return;
    const int n = s.n;
    std::vector<float> lDb(n), lFl, ex(n), sm(n);
    for (int i = 0; i < n; i++) {
        double sum = 0;
        for (int k = 0; k < LONG_N; k++) sum += s.longHist[k][i];
        lDb[i] = (float)(10 * std::log10(sum / LONG_N));
    }
    // Background = the local surroundings, not the band-wide floor: a weak
    // station sitting on a raised stretch (wideband noise, a broad
    // interferer) must stand out from what is right beside it. For each
    // point: the lower of the medians 1.6-4.5 kHz to its left and right.
    (void)lFl;
    {
        // medians per ~570 Hz block first, then per point the median of the
        // block medians 1.6-4.5 kHz to each side (was a median per point:
        // the same comparison, about 8x the CPU)
        const int bs = std::max(4, (int)std::lround(570 / g_hz_pt));
        const int nb = (n + bs - 1) / bs;
        std::vector<float> bmed(nb), tmp;
        for (int b = 0; b < nb; b++) {
            tmp.assign(lDb.begin() + b * bs, lDb.begin() + std::min(n, (b + 1) * bs));
            std::nth_element(tmp.begin(), tmp.begin() + tmp.size() / 2, tmp.end());
            bmed[b] = tmp[tmp.size() / 2];
        }
        const double d0 = 1600 / g_hz_pt, d1 = 4500 / g_hz_pt;
        std::vector<float> side;
        auto side_med = [&](int b0, int b1) -> float {   // inclusive block range
            side.clear();
            for (int b = std::max(0, b0); b <= std::min(nb - 1, b1); b++) side.push_back(bmed[b]);
            if (side.size() < 2) return 1e9f;
            std::nth_element(side.begin(), side.begin() + side.size() / 2, side.end());
            return side[side.size() / 2];
        };
        for (int i = 0; i < n; i++) {
            const float bl = side_med((int)std::ceil((i - d1) / bs), (int)std::floor((i - d0) / bs) - 1);
            const float br = side_med((int)std::ceil((i + d0) / bs) + 1, (int)std::floor((i + d1) / bs));
            const float bg = std::min(bl, br);
            ex[i] = bg < 1e8f ? lDb[i] - bg : 0.0f;
        }
    }
    const int hw = std::max(2, (int)std::lround(150 / g_hz_pt));
    for (int i = 0; i < n; i++) {
        double a = 0; int c = 0;
        for (int j = std::max(0, i - hw); j <= std::min(n - 1, i + hw); j++) { a += ex[j]; c++; }
        sm[i] = (float)(a / c);
    }
    const int minPts = (int)std::lround(VOICE_MIN_HZ / g_hz_pt), maxPts = (int)std::lround(VOICE_MAX_HZ / g_hz_pt);
    for (int i = 0; i < n;) {
        if (sm[i] < WEAK_DB) { i++; continue; }
        int a = i;
        while (i < n && sm[i] >= WEAK_DB) i++;
        const int e = i - 1;
        if (e - a + 1 < minPts || e - a + 1 > maxPts) continue;
        const double lo = s.hz0 + a * g_hz_pt, hi = s.hz0 + (e + 1) * g_hz_pt;
        bool covered = false;   // the fast pass has it (or anything of 10 dB there)
        for (auto [sl, sh] : seen) if (sl < hi && sh > lo) { covered = true; break; }
        for (const Cand &c : cands) if (c.lo < hi && c.hi > lo) { covered = true; break; }
        // a held digital/CW marker there: a bursty mode (FT4/FT8) between bursts
        for (const Track &t : s.tracks)
            if (t.confirmed && t.kind != K_VOICE && t.lo < hi + 300 && t.hi > lo - 300) { covered = true; break; }
        if (covered) continue;
        // lean: energy centroid across the hump
        double eS = 0, eC = 0; int pk = a;
        for (int j = a; j <= e; j++) {
            const double p = std::pow(10.0, std::max(0.0f, ex[j]) / 10.0) - 1;
            eS += p; eC += p * (j - a);
            if (sm[j] > sm[pk]) pk = j;
        }
        const double cen = eS > 0 ? eC / eS / (e - a) : 0.5;
        if (std::fabs(cen - 0.5) < WEAK_LEAN) continue;
        // speech moves: band power across the 2 s averages in the history
        double b1 = 0, b2 = 0;
        for (int k = 0; k < LONG_N; k++) {
            double sum = 0;
            for (int j = a; j <= e; j++) sum += s.longHist[k][j];
            const double db = 10 * std::log10(sum);
            b1 += db; b2 += db * db;
        }
        const double m = b1 / LONG_N, var = std::sqrt(std::max(0.0, b2 / LONG_N - m * m));
        if (var < WEAK_VAR_DB) continue;
        Cand c{};
        c.lo = lo; c.hi = hi; c.width = hi - lo;
        std::vector<float> v(ex.begin() + a, ex.begin() + e + 1);
        std::sort(v.begin(), v.end());
        c.snr = v[(size_t)(v.size() * 0.9)];
        if (c.snr >= MIN_SNR_DB) continue;   // not weak: the fast pass's business
        c.cen = cen;
        c.pkHz = s.hz0 + (pk + 0.5) * g_hz_pt;
        c.kind = K_VOICE;
        cands.push_back(c);
    }
}

void analyse(Segment &s, const int8_t *ring, int head, double now, Work &w) {
    const int W = g_W, n = s.n;
    w.avgDb.assign(n, 0);
    for (int i = 0; i < n; i++) {
        double sum = 0;
        for (int k = 0; k < W; k++) sum += pw(ring[(size_t)k * n + i]);
        w.avgDb[i] = (float)(10 * std::log10(sum / W));
    }
    if ((int)s.longHist.size() != LONG_N) s.longHist.assign(LONG_N, std::vector<float>(n, 0.0f));
    {
        auto &h = s.longHist[s.longHead];
        for (int i = 0; i < n; i++) h[i] = std::pow(10.0f, w.avgDb[i] / 10.0f);
        s.longHead = (s.longHead + 1) % LONG_N;
        if (s.longFill < LONG_N) s.longFill++;
    }
    noise_floor(s, w);
    w.occ.assign(n, 0);
    for (int k = 0; k < W; k++) {
        const int8_t *r = ring + (size_t)k * n;
        for (int i = 0; i < n; i++)
            if (r[i] * 0.5f - w.floorDb[i] > OCC_DB) w.occ[i] += 1.0f / W;
    }
    w.occS.resize(n);
    for (int i = 0; i < n; i++)
        w.occS[i] = (w.occ[std::max(0, i - 1)] + w.occ[i] + w.occ[std::min(n - 1, i + 1)]) / 3;

    // runs of "on" points, merged across small gaps
    const int gap = (int)std::lround(GAP_HZ / g_hz_pt);
    std::vector<std::pair<int, int>> runs;
    int a = -1, lastOn = -1000000;
    for (int i = 0; i <= n; i++) {
        bool on = i < n && w.occS[i] >= OCC_MIN;
        if (!on) continue;
        if (a < 0) a = i;
        else if (i - lastOn > gap + 1) { runs.push_back({a, lastOn}); a = i; }
        lastOn = i;
    }
    if (a >= 0) runs.push_back({a, lastOn});

    // split runs too wide for one SSB signal at their deepest dip
    const int minPts = (int)std::lround(VOICE_MIN_HZ / g_hz_pt);
    const int maxPts = (int)std::lround(VOICE_MAX_HZ / g_hz_pt);
    const int shw = std::max(2, (int)std::lround(150 / g_hz_pt));
    w.sm.resize(n);
    for (int i = 0; i < n; i++) {
        double s2 = 0;
        int c2 = 0;
        for (int j = std::max(0, i - shw); j <= std::min(n - 1, i + shw); j++) { s2 += w.avgDb[j] - w.floorDb[j]; c2++; }
        w.sm[i] = (float)(s2 / c2);
    }
    // Trim splatter off the OUTER edges of a wide run: the 5-10 dB tails of a
    // strong SSB station made it look 4 kHz wide, so it was split in two and
    // its sideband misread. Only the edges go -- a weaker station inside a
    // group stays for the split below. CW-wide runs are left alone.
    auto trim_edges = [&](int &ta, int &te) {
        if ((te - ta + 1) * g_hz_pt <= CW_MAX_HZ) return;
        std::vector<float> srt(w.sm.begin() + ta, w.sm.begin() + te + 1);
        std::sort(srt.begin(), srt.end());
        // only tails far below a STRONG signal go; a weak signal (strong level
        // under CORE_DB) is never trimmed -- its own band is only a few dB up
        const float thr = srt[(size_t)(srt.size() * 0.9)] - (float)CORE_DB;
        if (thr <= 0) return;
        while (ta < te && w.sm[ta] < thr) ta++;
        while (te > ta && w.sm[te] < thr) te--;
    };
    for (auto &rn : runs) trim_edges(rn.first, rn.second);
    std::vector<std::pair<int, int>> pieces, stack(runs.rbegin(), runs.rend());
    while (!stack.empty()) {
        auto [ps, pe] = stack.back();
        stack.pop_back();
        if (pe - ps + 1 <= maxPts || pe - ps + 1 < 2 * minPts) { pieces.push_back({ps, pe}); continue; }
        int best = -1;
        float bv = 1e9f;
        for (int i = ps + minPts; i <= pe - minPts; i++)
            if (w.sm[i] < bv) { bv = w.sm[i]; best = i; }
        if (best < 0) { pieces.push_back({ps, pe}); continue; }
        float left = *std::max_element(w.sm.begin() + ps, w.sm.begin() + best);
        float right = *std::max_element(w.sm.begin() + best + 1, w.sm.begin() + pe + 1);
        if (std::min(left, right) - bv < SPLIT_DB) { pieces.push_back({ps, pe}); continue; }
        stack.push_back({best + 1, pe});
        stack.push_back({ps, best});
    }

    // classify
    std::vector<Cand> cands;
    std::vector<std::pair<double, double>> seen;   // every run's edges, kept or not
    for (auto [ps, pe] : pieces) {
        trim_edges(ps, pe);   // a piece's own tails, after the split
        Cand c = features(s, ring, head, ps, pe, w);
        c.kind = classify(c);
        if (c.snr >= MIN_SNR_DB) seen.push_back({c.lo, c.hi});
        if (c.kind != K_NONE) cands.push_back(c);
    }
    weak_voice(s, seen, cands);

    // track (one track per position, kind by majority vote)
    for (auto &tr : s.tracks) tr.hist.push_back(0);
    for (const Cand &c : cands) {
        double cHz = c.kind == K_VOICE ? (c.lo + c.hi) / 2 : c.pkHz;
        if (cHz < s.f0 || cHz > s.f1) continue;
        double reach = c.kind == K_VOICE ? MATCH_HZ : c.kind == K_CW ? 120 : 300;
        Track *best = nullptr;
        double bd = 1e18;
        for (auto &tr : s.tracks) {
            double d = std::fabs(tr.hz - cHz);
            if (d < std::max(reach, tr.reach) && d < bd && tr.hist.back() == 0) { bd = d; best = &tr; }
        }
        if (!best) {
            Track t;
            t.id = g_next_id++;
            t.hz = cHz;
            t.hist = {1};
            t.first = now;
            t.onSince = now;
            s.tracks.push_back(std::move(t));
            best = &s.tracks.back();
        } else {
            best->hist.back() = 1;
        }
        for (double &v : best->votes) v *= 0.9;
        best->votes[c.kind] += 1;
        int k = K_VOICE;
        for (int q = K_CW; q <= K_DIG; q++) if (best->votes[q] > best->votes[k]) k = q;
        best->kind = (Kind)k;
        best->reach = reach;
        best->hz = 0.7 * best->hz + 0.3 * cHz;
        best->lo = c.lo; best->hi = c.hi; best->snr = c.snr;
        if (c.kind == K_VOICE)
            best->sbScore = 0.85 * best->sbScore + (c.cen > 0.58 ? 1.0 : c.cen < 0.42 ? -1.0 : 0.0);
        if (best->last >= 0 && now - best->last > 1.5) best->onSince = now;
        best->last = now;
    }
    // Two SSB voice tracks closer than one channel are one signal that the
    // splitter cut differently from tick to tick: fold the younger into the
    // older (it keeps its history, so the shown marker doesn't swap).
    for (size_t i = 0; i < s.tracks.size(); i++) {
        if (s.tracks[i].kind != K_VOICE) continue;
        for (size_t j = i + 1; j < s.tracks.size(); j++) {
            Track &a = s.tracks[i], &b = s.tracks[j];
            if (b.kind != K_VOICE || std::fabs(a.hz - b.hz) >= SSB_MERGE_HZ) continue;
            Track &keep = a.first <= b.first ? a : b;
            Track &gone = a.first <= b.first ? b : a;
            if (gone.last > keep.last) {   // the newer sighting wins the position
                keep.hz = gone.hz; keep.lo = gone.lo; keep.hi = gone.hi;
                keep.snr = gone.snr; keep.last = gone.last;
            }
            for (size_t h = 0; h < keep.hist.size() && h < gone.hist.size(); h++)
                keep.hist[keep.hist.size() - 1 - h] |= gone.hist[gone.hist.size() - 1 - h];
            for (int q = 0; q < 4; q++) keep.votes[q] += gone.votes[q];
            keep.sbScore += gone.sbScore;
            keep.confirmed = keep.confirmed || gone.confirmed;
            gone.kind = K_NONE;           // removed below
            gone.last = -1e9; gone.first = -1e9;
        }
    }
    s.tracks.erase(std::remove_if(s.tracks.begin(), s.tracks.end(),
                                  [](const Track &t) { return t.first < -1e8; }), s.tracks.end());
    for (auto &tr : s.tracks) {
        if ((int)tr.hist.size() > CONFIRM_OF) tr.hist.erase(tr.hist.begin());
        int sum = 0;
        for (int h : tr.hist) sum += h;
        if (!tr.confirmed && sum >= CONFIRM_N) tr.confirmed = true;
    }
    s.tracks.erase(std::remove_if(s.tracks.begin(), s.tracks.end(), [&](const Track &tr) {
        double ref = tr.last >= 0 ? tr.last : tr.first;
        return now - ref >= (tr.confirmed ? HOLD_S : CONFIRM_OF + 0.001);
    }), s.tracks.end());
}

void append_markers(const Segment &s, double now, std::string &out, bool &first) {
    // Overlapping markers are one signal seen twice (a QSO split differently
    // from one tick to the next, an FT8 cluster): keep the freshest, strongest.
    std::vector<const Track *> show;
    for (const auto &tr : s.tracks) {
        if (!tr.confirmed || tr.kind == K_NONE) continue;
        // a narrow line on without a break for ages = a carrier or a birdie
        if (tr.kind == K_DIG && tr.hi - tr.lo <= NARROW_HZ && now - tr.onSince > CARRIER_MIN_S) continue;
        show.push_back(&tr);
    }
    std::sort(show.begin(), show.end(), [&](const Track *a, const Track *b) {
        const double sa = a->snr - (now - a->last) * 0.5, sb = b->snr - (now - b->last) * 0.5;
        return sa > sb;
    });
    std::vector<const Track *> kept;
    for (const Track *t : show) {
        bool dup = false;
        for (const Track *k : kept) {
            const double ov = std::min(t->hi, k->hi) - std::max(t->lo, k->lo);
            const double w = std::min(t->hi - t->lo, k->hi - k->lo);
            if (ov > 0.5 * w || std::fabs(t->hz - k->hz) < 100 ||
                (t->kind == K_VOICE && k->kind == K_VOICE && std::fabs(t->hz - k->hz) < SSB_MERGE_HZ)) { dup = true; break; }
        }
        if (!dup) kept.push_back(t);
    }
    std::sort(kept.begin(), kept.end(), [](const Track *a, const Track *b) { return a->hz < b->hz; });
    char buf[256];
    for (const Track *tp : kept) {
        const Track &tr = *tp;
        const char *k = tr.kind == K_VOICE ? "ssb" : tr.kind == K_CW ? "cw" : "dig";
        const char *mode;
        double dial;
        if (tr.kind == K_VOICE) {
            // the suppressed carrier sits at the edge the speech energy leans to
            // energy leaning to the top = carrier on top = LSB; undecided
            // votes fall back to the band's convention
            bool lsb = s.lsb;
            if (tr.sbScore > 1.0) lsb = true; else if (tr.sbScore < -1.0) lsb = false;
            mode = lsb ? "LSB" : "USB";
            // the core edge is the carrier side's filter edge (~100-300 Hz
            // audio); the page snaps the click to .000/.500 kHz
            dial = lsb ? tr.hi + 100 : tr.lo - 100;
        } else if (tr.kind == K_CW) {
            mode = "CW";
            dial = tr.hz;
        } else {
            // a digital signal at ~1500 Hz audio suits every decoder's window
            mode = "USB";
            dial = tr.hz - 1500;
        }
        std::snprintf(buf, sizeof buf,
                      "%s{\"k\":\"%s\",\"f\":%lld,\"lo\":%lld,\"hi\":%lld,\"dial\":%lld,\"m\":\"%s\",\"snr\":%d,\"age\":%d}",
                      first ? "" : ",", k, (long long)std::llround(tr.hz), (long long)std::llround(tr.lo),
                      (long long)std::llround(tr.hi), (long long)std::llround(dial), mode,
                      (int)std::lround(tr.snr), (int)std::lround(now - tr.last));
        out += buf;
        first = false;
    }
}

std::vector<std::vector<int8_t>> g_snap;
Work g_work;

// One analysis pass. now = seconds on any steady clock.
void tick(double now, bool check_stale) {
    int head;
    {
        std::scoped_lock lk(g_feed_mtx);
        if (g_filled < g_W) return;
        if (check_stale && std::chrono::steady_clock::now() - g_last_feed > std::chrono::seconds(3)) return;
        g_snap.resize(g_segs.size());
        for (size_t i = 0; i < g_segs.size(); i++) g_snap[i] = g_segs[i].ring;
        head = g_head;
    }
    std::string out = "{\"t\":" + std::to_string((long long)std::time(nullptr)) + ",\"markers\":[";
    bool first = true;
    for (size_t i = 0; i < g_segs.size(); i++) {
        analyse(g_segs[i], g_snap[i].data(), head, now, g_work);
        append_markers(g_segs[i], now, out, first);
    }
    out += "]}";
    std::scoped_lock lk(g_json_mtx);
    g_json = std::move(out);
}

void worker() {
    const auto t0 = std::chrono::steady_clock::now();
    while (g_run.load()) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        tick(std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), true);
    }
}

}  // namespace

void activity_init(const ActivitySetup &s) {
    if (!s.enabled || s.fft_result_size <= 0 || s.total_bandwidth <= 0) return;
    for (int q = -128; q < 128; q++) g_pw[q + 128] = (float)std::pow(10.0, q * 0.05);
    const double binHz = s.total_bandwidth / s.fft_result_size;
    int level = 0;
    for (int l = 1; l < s.downsample_levels; l++)
        if (std::fabs(binHz * (1 << l) - TARGET_HZ_PER_PT) < std::fabs(binHz * (1 << level) - TARGET_HZ_PER_PT)) level = l;
    g_hz_pt = binHz * (1 << level);
    g_level_offset = 0;
    for (int l = 0; l < level; l++) g_level_offset += (size_t)(s.fft_result_size >> l);
    const int levelN = s.fft_result_size >> level;
    g_W = std::max(4, (int)std::lround(WIN_S * s.frame_fps));

    const auto &bands = s.bands.empty() ? DEFAULT_BANDS : s.bands;
    const double top = s.basefreq + s.total_bandwidth;
    size_t pts = 0;
    for (auto [f0, f1] : bands) {
        // keep 3 kHz clear of the coverage edges
        const int64_t a = std::max<int64_t>(f0, s.basefreq + 3000);
        const int64_t b = std::min<int64_t>(f1, (int64_t)top - 3000);
        if (b - a < 5000) continue;
        Segment g;
        g.f0 = a; g.f1 = b;
        // a margin either side so the floor and runs at the band edge are whole
        const int i0 = std::max(0, (int)std::floor((a - 3000 - s.basefreq) / g_hz_pt));
        const int i1 = std::min(levelN, (int)std::ceil((b + 3000 - s.basefreq) / g_hz_pt));
        g.off = i0;
        g.n = i1 - i0;
        g.hz0 = s.basefreq + i0 * g_hz_pt;
        g.lsb = a < 10000000;
        g.ring.assign((size_t)g_W * g.n, -128);
        pts += g.n;
        g_segs.push_back(std::move(g));
    }
    if (g_segs.empty()) {
        std::cout << "Activity markers: no amateur band inside this receiver's coverage" << std::endl;
        return;
    }
    std::cout << "Activity markers: " << g_segs.size() << " band(s), " << pts << " points at "
              << g_hz_pt << " Hz" << std::endl;
    g_enabled = true;
    if (s.no_thread) return;   // offline test drives activity_tick() itself
    g_run = true;
    g_thread = std::thread(worker);
}

void activity_tick(double now) { tick(now, false); }

void activity_feed(const int8_t *quantized) {
    if (!g_enabled.load(std::memory_order_relaxed)) return;
    std::scoped_lock lk(g_feed_mtx);
    const auto now = std::chrono::steady_clock::now();
    if (now - g_last_feed > std::chrono::seconds(2)) g_filled = 0;  // FFT was idle: start over
    g_last_feed = now;
    const int8_t *lvl = quantized + g_level_offset;
    for (auto &s : g_segs) std::memcpy(s.ring.data() + (size_t)g_head * s.n, lvl + s.off, s.n);
    g_head = (g_head + 1) % g_W;
    if (g_filled < g_W) g_filled++;
}

std::string activity_json() {
    if (!g_enabled.load()) return "";
    std::scoped_lock lk(g_json_mtx);
    return g_json.empty() ? std::string("{\"t\":0,\"markers\":[]}") : g_json;
}

void activity_stop() {
    if (!g_run.exchange(false)) return;
    if (g_thread.joinable()) g_thread.join();
}
