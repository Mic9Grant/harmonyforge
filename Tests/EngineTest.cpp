// © 2026 Danvion Michael Grant — all rights reserved
// Harmony Forge — engine unit test (no JUCE).
#include "../Source/HarmonyEngine.h"
#include <cstdio>
#include <ctime>
#include <memory>
#include <vector>

static int failures = 0;
#define CHECK(cond, ...) do { if (cond) { std::printf ("  PASS  "); } else { std::printf ("  FAIL  "); ++failures; } std::printf (__VA_ARGS__); std::printf ("\n"); } while (0)

// Frequency of a (near-periodic) signal via the YIN difference function.
static double estimateHz (const std::vector<float>& x, size_t start, size_t len, double fs, double lo = 60, double hi = 1500)
{
    const int tMin = (int) (fs / hi), tMax = (int) (fs / lo);
    std::vector<double> d ((size_t) tMax + 2, 0.0);
    double run = 0; int best = -1;
    for (int t = 1; t <= tMax; ++t)
    {
        double s = 0; for (size_t j = 0; j < len; ++j) { double df = x[start + j] - x[start + j + (size_t) t]; s += df * df; }
        run += s; d[(size_t) t] = run > 0 ? s * t / run : 1;
    }
    for (int t = tMin; t < tMax; ++t) if (d[(size_t) t] < 0.15) { while (t + 1 < tMax && d[(size_t) t + 1] < d[(size_t) t]) ++t; best = t; break; }
    if (best < 0) return 0;
    double y0 = d[(size_t) best - 1], y1 = d[(size_t) best], y2 = d[(size_t) best + 1], den = y0 - 2 * y1 + y2;
    double tau = best + (std::abs (den) > 1e-12 ? 0.5 * (y0 - y2) / den : 0);
    return fs / tau;
}

static double cents (double a, double b) { return 1200.0 * std::log2 (a / b); }

struct Run { std::vector<float> dry, lead, hl, hr; };

static Run render (hf::HarmonyEngine& e, const std::vector<float>& in)
{
    Run r; r.dry.resize (in.size()); r.lead.resize (in.size()); r.hl.resize (in.size()); r.hr.resize (in.size());
    for (size_t i = 0; i < in.size(); ++i) { e.processSample (in[i], r.dry[i], r.lead[i], r.hl[i], r.hr[i]); e.display.clear(); }
    return r;
}

// A vocal-ish test tone: harmonics with a falling spectrum.
static std::vector<float> voice (double hz, double fs, double secs, double amp = 0.4)
{
    std::vector<float> v ((size_t) (fs * secs));
    for (size_t i = 0; i < v.size(); ++i)
    {
        double s = 0; for (int h = 1; h <= 12; ++h) s += std::sin (2 * M_PI * hz * h * i / fs) / (h * 1.3);
        v[i] = (float) (amp * s * 0.5);
    }
    return v;
}

int main()
{
    const double fs = 44100.0;
    auto e = std::make_unique<hf::HarmonyEngine>();
    e->prepare (fs);
    std::printf ("Latency: %d samples (%.1f ms)\n", e->getLatencySamples(), 1000.0 * e->getLatencySamples() / fs);

    // 1. Pitch detection
    {
        hf::Params p; p.scale = hf::Chromatic; p.amount = 0; e->setParams (p); e->reset();
        auto in = voice (220.0, fs, 1.0);
        render (*e, in);
        CHECK (e->lastVoiced && std::abs (e->lastDetMidi - 57.0f) < 0.1f, "detects A3 (220 Hz): midi %.3f", e->lastDetMidi);
        e->reset();
        auto in2 = voice (98.0, fs, 1.0);
        render (*e, in2);
        CHECK (e->lastVoiced && std::abs (e->lastDetMidi - 43.0f) < 0.1f, "detects G2 (98 Hz): midi %.3f", e->lastDetMidi);
    }

    // 2. Dry path is exactly latency-aligned
    {
        hf::Params p; e->setParams (p); e->reset();
        auto in = voice (220.0, fs, 0.5);
        auto r = render (*e, in);
        const int L = e->getLatencySamples();
        double maxErr = 0; for (size_t i = (size_t) L; i < in.size(); ++i) maxErr = std::max (maxErr, (double) std::abs (r.dry[i] - in[i - (size_t) L]));
        CHECK (maxErr == 0.0, "dry output = input delayed by exactly %d samples", L);
    }

    // 3. Auto-tune: 225 Hz (+39 cents sharp of A3) corrected to 220 Hz
    {
        hf::Params p; p.scale = hf::Chromatic; p.retuneMs = 0; p.amount = 1; p.naturalVibrato = 0; e->setParams (p); e->reset();
        auto in = voice (225.0, fs, 1.5);
        auto r = render (*e, in);
        const double f = estimateHz (r.lead, (size_t) (fs * 0.8), 8192, fs);
        CHECK (std::abs (cents (f, 220.0)) < 8.0, "lead corrected 225 Hz -> %.2f Hz (%.1f cents from 220)", f, cents (f, 220.0));
        const double fd = estimateHz (r.dry, (size_t) (fs * 0.8), 8192, fs);
        CHECK (std::abs (cents (fd, 225.0)) < 3.0, "dry still 225 Hz (%.2f)", fd);
    }

    // 4. Correction amount 0 leaves pitch alone
    {
        hf::Params p; p.scale = hf::Chromatic; p.retuneMs = 0; p.amount = 0; e->setParams (p); e->reset();
        auto r = render (*e, voice (225.0, fs, 1.5));
        const double f = estimateHz (r.lead, (size_t) (fs * 0.8), 8192, fs);
        CHECK (std::abs (cents (f, 225.0)) < 8.0, "amount 0: lead stays at 225 Hz (%.2f)", f);
    }

    // 5. Diatonic harmony: A3 in C major, +3rd -> C4 (261.63 Hz); -Oct -> A2 (110 Hz)
    {
        hf::Params p; p.scale = hf::Major; p.key = 0; p.retuneMs = 0;
        p.voice[0].on = true; p.voice[0].interval = 10; p.voice[0].pan = 0; p.voice[0].glideMs = 0;
        p.spread = 0; e->setParams (p); e->reset();
        auto r = render (*e, voice (220.0, fs, 1.5));
        const double f = estimateHz (r.hl, (size_t) (fs * 0.8), 8192, fs);
        CHECK (std::abs (cents (f, 261.63)) < 10.0, "voice 1 '+3rd' over A3 in C major = %.2f Hz (C4 = 261.63)", f);

        p.voice[0].interval = 1; e->setParams (p); e->reset();
        r = render (*e, voice (220.0, fs, 1.5));
        const double f2 = estimateHz (r.hl, (size_t) (fs * 0.8), 8192, fs, 60, 400);
        CHECK (std::abs (cents (f2, 110.0)) < 10.0, "voice 1 '-Oct' = %.2f Hz (A2 = 110)", f2);
    }

    // 6. Chromatic +7 semitones over A3 -> E4 (329.63)
    {
        hf::Params p; p.harmonyMode = 1; p.voice[0].on = true; p.voice[0].semis = 7; p.voice[0].glideMs = 0; p.spread = 0;
        e->setParams (p); e->reset();
        auto r = render (*e, voice (220.0, fs, 1.5));
        const double f = estimateHz (r.hl, (size_t) (fs * 0.8), 8192, fs);
        CHECK (std::abs (cents (f, 329.63)) < 10.0, "chromatic +7 = %.2f Hz (E4 = 329.63)", f);
    }

    // 7. MIDI chord mode: hold D4 (62) -> voice 1 sings 293.66 Hz
    {
        hf::Params p; p.harmonyMode = 2; p.voice[0].on = true; p.voice[0].glideMs = 0; p.spread = 0;
        e->setParams (p); e->reset(); e->noteOn (62);
        auto r = render (*e, voice (220.0, fs, 1.5));
        const double f = estimateHz (r.hl, (size_t) (fs * 0.8), 8192, fs);
        CHECK (std::abs (cents (f, 293.66)) < 10.0, "MIDI chord D4 = %.2f Hz", f);
        e->allNotesOff();
    }

    // 8. MIDI target auto-tune: hold G (67) and sing 200 Hz (~G3 -37c) -> 196 Hz
    {
        hf::Params p; p.targetMode = 1; p.retuneMs = 0; p.naturalVibrato = 0; e->setParams (p); e->reset(); e->noteOn (67);
        auto r = render (*e, voice (200.0, fs, 1.5));
        const double f = estimateHz (r.lead, (size_t) (fs * 0.8), 8192, fs);
        CHECK (std::abs (cents (f, 196.0)) < 8.0, "MIDI target G: 200 Hz -> %.2f Hz (G3 = 196)", f);
        e->allNotesOff();
    }

    // 9. Determinism + seed changes choir
    {
        hf::Params p; p.voice[0].on = true; p.voice[1].on = true; p.choirSize = 6; p.spread = 0.8f; p.seed = 7;
        e->setParams (p); e->reset();
        auto in = voice (220.0, fs, 1.0);
        auto a = render (*e, in);
        e->reset(); auto b = render (*e, in);
        bool same = a.hl == b.hl && a.hr == b.hr && a.lead == b.lead;
        CHECK (same, "same seed -> identical output");
        p.seed = 8; e->setParams (p); e->reset(); auto c = render (*e, in);
        CHECK (c.hl != a.hl, "different seed -> different choir");
        bool finite = true; double peak = 0;
        for (size_t i = 0; i < a.hl.size(); ++i) { finite &= std::isfinite (a.hl[i]) && std::isfinite (a.hr[i]); peak = std::max (peak, (double) std::abs (a.hl[i])); }
        CHECK (finite && peak > 0.05 && peak < 4.0, "6-voice choir finite and audible (peak %.3f)", peak);
    }

    // 10. Silence and noise: harmonies stay quiet
    {
        hf::Params p; p.voice[0].on = true; e->setParams (p); e->reset();
        std::vector<float> sil ((size_t) fs, 0.0f);
        auto r = render (*e, sil);
        double pk = 0; for (float x : r.hl) pk = std::max (pk, (double) std::abs (x));
        CHECK (pk == 0.0, "silence -> silent harmony");
        hf::SplitMix64 rng (3); std::vector<float> noise ((size_t) fs);
        for (auto& x : noise) x = (float) (rng.bi() * 0.3);
        e->reset(); r = render (*e, noise);
        double eh = 0, en = 0; for (size_t i = 0; i < noise.size(); ++i) { eh += r.hl[i] * r.hl[i]; en += noise[i] * noise[i]; }
        CHECK (eh < 0.02 * en, "noise/sibilance bypass: harmony energy %.4f of input", eh / en);
    }

    // 11. CPU sanity at 4 voices x 8 choir
    {
        hf::Params p; for (auto& v : p.voice) v.on = true; p.choirSize = 8; e->setParams (p); e->reset();
        auto in = voice (220.0, fs, 2.0);
        auto t0 = std::clock(); render (*e, in); auto t1 = std::clock();
        const double secs = double (t1 - t0) / CLOCKS_PER_SEC;
        CHECK (secs < 2.0, "32 choir voices: %.2fs CPU for 2s audio (%.0f%% of real time)", secs, 100.0 * secs / 2.0);
    }

    std::printf (failures ? "\n%d FAILURE(S)\n" : "\nALL ENGINE TESTS PASSED\n", failures);
    return failures ? 1 : 0;
}
