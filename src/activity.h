#pragma once
// activity.h — "Activity markers": finds SSB voice, CW and digital signals in
// the amateur bands from the waterfall spectrum the server already computes,
// and serves them as /activity.json for the markers along the top of the
// spectrum display.
//
// No audio is decoded. The FFT thread hands over each browser waterfall frame
// (activity_feed: a memcpy of the band slices); a background thread looks at
// the last two seconds once a second, classifies what it sees, applies
// hysteresis, and publishes the result. Ported from the offline detector in
// ~/sdr-shots/scripts/activity/detector.mjs (phase 0), which holds the tests.
//
// Config ([activity] in the receiver's TOML):
//   enabled = true            switch it off entirely
//   bands   = ["7000000-7200000", ...]   optional; default = the amateur
//                             allocations inside this receiver's coverage
#include <cstdint>
#include <string>
#include <vector>

struct ActivitySetup {
    bool enabled = true;
    std::vector<std::pair<int64_t, int64_t>> bands;  // empty = defaults
    int64_t basefreq = 0;
    double total_bandwidth = 0;   // Hz across fft_result_size bins
    int fft_result_size = 0;
    int downsample_levels = 1;
    double frame_fps = 14.3;      // browser waterfall frames per second
    bool no_thread = false;       // offline test: no worker, call activity_tick()
};

// Called once at startup (before the FFT thread runs).
void activity_init(const ActivitySetup &s);
// Called by the FFT thread on every browser waterfall frame with the
// quantized buffer (all downsample levels back to back).
void activity_feed(const int8_t *quantized);
// Latest result as JSON ({"t":..,"markers":[...]}); "" when disabled.
std::string activity_json();
void activity_stop();
// Offline test only: one analysis pass at time `now` (seconds).
void activity_tick(double now);
