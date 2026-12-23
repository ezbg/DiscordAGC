// Runs the real AGC code (struct Plugin, extracted from the plugin source by run.sh) on synthetic signals.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>
typedef void* HWND;
struct AEffect { int unused; };
struct Slot { std::atomic<int> used{0}; std::atomic<float> gainDb{0}, speechDb{0}, noiseDb{0}, outDb{0}; std::atomic<long> blocks{0}, speechFrames{0}; };
static Slot g_slot[8];
static std::atomic<float> g_lastGain{0.f};
static const float kTargetDb = -18.f;
#include "agc_extract.inc"

static int fails = 0;
static void check(const char* name, bool ok) { printf("  %s  %s\n", ok ? "ok  " : "FAIL", name); fails += !ok; }
static float db(float x) { return std::pow(10.f, x / 20.f); }
static unsigned seed = 1;
static float rnd() { seed = seed * 1664525u + 1013904223u; return (float)(int32_t)seed / 2147483648.f; }

struct Run { float peak = 0, lastRms = -200; bool finite = true; };
static Run feed(Plugin& p, std::vector<float> x, int block, bool inPlace = false) {
    Run r; std::vector<float> y(x.size()); double acc = 0; size_t cnt = 0;
    for (size_t i = 0; i < x.size();) {
        int n = block ? block : 1 + (int)((rnd() + 1) * 1000);
        n = (int)std::min<size_t>(n, x.size() - i);
        float *in = x.data() + i, *out = inPlace ? in : y.data() + i;
        p.process(&in, &out, n);
        for (int k = 0; k < n; k++) {
            if (!std::isfinite(out[k])) r.finite = false;
            r.peak = std::max(r.peak, std::fabs(out[k]));
            if (i + k >= x.size() / 2) { acc += (double)out[k] * out[k]; cnt++; }
        }
        i += n;
    }
    r.lastRms = (float)(10 * std::log10(acc / cnt + 1e-20));
    return r;
}
static std::vector<float> noise(double sec, float level, double sr = 48000) {
    std::vector<float> v((size_t)(sec * sr)); for (auto& s : v) s = rnd() * level * 1.732f; return v;
}
// 400 ms of voice, 200 ms of room noise, repeated
static std::vector<float> speech(double sec, float level, float room = -75) {
    std::vector<float> v = noise(sec, 1.f);
    for (size_t i = 0; i < v.size(); i++) v[i] *= i % 28800 < 19200 ? level : db(room);
    return v;
}
// Voice behind a gate (rnnoise): syllables, then pauses of pure digital silence, cut dead or faded out.
// hold = seconds of room noise at -55 dBFS that the gate still lets through after each sentence.
static std::vector<float> gated(double sec, float level, double pause, double fade, double hold = 0) {
    std::vector<float> v((size_t)(sec * 48000));
    const size_t period = (size_t)((3 + pause) * 48000);
    for (size_t i = 0; i < v.size(); i++) {
        const double t = (i % period) / 48000.0, a = t - 3; const float n = rnd() * 1.732f;
        if (a < 0) v[i] = n * level * 1.3f * (float)std::max(0.1, 0.55 + 0.45 * std::sin(6.2832 * 4 * t)) + n * db(-75);
        else if (a < hold) v[i] = n * db(-55);
        else v[i] = a - hold < fade ? n * level * 0.1f * (float)(1 - (a - hold) / fade) : 0.f;
    }
    return v;
}
static float lowestGain(double pause, double fade, float level, double hold) {
    Plugin p; p.setup(); float low = 99; std::vector<float> v = gated(60, db(level), pause, fade, hold);
    for (size_t i = 0; i < v.size(); i++) { p.run(v[i]); if (i > 48000 * 30) low = std::min(low, p.gDb); }
    return low;
}
int main(int argc, char**) {
    // Lowest gain over the last 30 s with the first published version (commit 72cd7b7), same signals:
    // "t 1" prints the table.
    static const float ref[4][5][2] = {
        {{13.67f, 23.51f}, {13.67f, 23.52f}, {13.67f, 23.51f}, {13.67f, 23.52f}, {13.68f, 23.52f}},
        {{13.67f, 23.51f}, {13.67f, 23.52f}, {13.67f, 23.51f}, {13.70f, 23.52f}, {13.69f, 23.52f}},
        {{0.85f, 10.85f}, {13.68f, 23.52f}, {13.67f, 23.51f}, {13.71f, 23.52f}, {13.69f, 23.52f}},
        {{2.03f, 5.58f}, {13.68f, 23.52f}, {13.67f, 23.51f}, {13.71f, 23.54f}, {13.69f, 23.53f}}};
    static const double kind[4][2] = {{0, 0}, {0.05, 0}, {0.5, 0}, {0, 0.2}}; // fade, hold
    for (int k = 0; k < 4; k++) for (int j = 0; j < 5; j++) for (int l = 0; l < 2; l++) {
        const double pause = (const double[]){0.2, 0.5, 1, 2, 5}[j]; const float level = l ? -40.f : -30.f;
        seed = 1; const float g = lowestGain(pause, kind[k][0], level, std::min(kind[k][1], pause));
        if (argc > 1) { printf("%.2ff%s", g, l ? (j < 4 ? "}, {" : "}},\n{{") : ", "); continue; }
        char t[140]; snprintf(t, sizeof t, "gate, fade %.2f s, hold %.1f s, pause %.1f s, voice %.0f dBFS: gain %.1f dB (first version %.1f)", kind[k][0], kind[k][1], pause, level, g, ref[k][j][l]);
        check(t, std::fabs(g - ref[k][j][l]) < 0.5f);
    }
    if (argc > 1) return 0;
    for (double mute : {0.5, 5.0, 60.0}) {
        Plugin p; p.setup(); feed(p, speech(40, db(-30), -55), 480);
        const float before = feed(p, noise(3, db(-55)), 480).lastRms;
        feed(p, std::vector<float>((size_t)(48000 * mute), 0.f), 480);
        const Run r = feed(p, noise(10, db(-55)), 480);
        char t[140]; snprintf(t, sizeof t, "room noise at -55 dBFS: out at %.1f before a %.1f s mute, %.1f after", before, mute, r.lastRms);
        check(t, r.lastRms < before + 1);
    }
    const float nan = std::numeric_limits<float>::quiet_NaN(), inf = std::numeric_limits<float>::infinity();
    for (double sr : {8000.0, 44100.0, 48000.0, 96000.0, 192000.0})
        for (int block : {1, 7, 64, 480, 4096, 0}) {
            Plugin p; p.sr = sr; p.setup();
            Run a = feed(p, std::vector<float>((size_t)sr / 2, 0.f), block);
            Run b = feed(p, noise(0.5, 1.f, sr), block, true);
            std::vector<float> bad = noise(0.5, 0.1f, sr);
            for (size_t i = 0; i < bad.size(); i += 97) bad[i] = i % 3 == 0 ? nan : i % 3 == 1 ? inf : -3e38f;
            Run c = feed(p, bad, block);
            Run d = feed(p, noise(0.5, 0.1f, sr), block);
            const float peak = std::max({a.peak, b.peak, c.peak, d.peak});
            char t[120]; snprintf(t, sizeof t, "sr=%.0f block=%d finite, peak %.6f", sr, block, peak);
            check(t, a.finite && b.finite && c.finite && d.finite && peak <= 0.9f);
        }
    {   Plugin p; p.setup();
        feed(p, speech(20, db(-40)), 480);
        printf("        voice at -40 dBFS: gain %.1f dB\n", p.gDb); check("quiet voice raised to about -18 dBFS", std::fabs(-40 + p.gDb + 18) < 2); }
    {   Plugin p; p.setup(); feed(p, speech(5, db(-30)), 480);
        std::vector<float> one(480, 0.f); one[10] = inf; feed(p, one, 480);
        feed(p, speech(20, db(-30)), 480);
        printf("        voice at -30 dBFS after one Inf sample: gain %.1f dB\n", p.gDb); check("one Inf sample does not break the level", std::fabs(-30 + p.gDb + 18) < 2); }
    {   Plugin p; p.setup();
        feed(p, noise(20, db(-55)), 480); feed(p, speech(3, db(-30), -55), 480);
        feed(p, std::vector<float>(48000 * 5, 0.f), 480);
        Run r = feed(p, noise(10, db(-55)), 480);
        printf("        room noise at -55 dBFS after a mute comes out at %.1f dBFS\n", r.lastRms); check("mute button: room noise stays under -45 dBFS afterwards", r.lastRms < -45); }
    printf("%d failure(s)\n", fails);
    return fails != 0;
}
