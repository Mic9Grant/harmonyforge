// © 2026 Danvion Michael Grant — all rights reserved
// Harmony Forge — pitch tracking, auto-tune and PSOLA harmony/choir engine.
// Pure C++17, no JUCE dependency, so it can be unit-tested on its own.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

#ifndef M_PI
 #define M_PI 3.14159265358979323846
#endif

namespace hf
{

// ---------------------------------------------------------------- utilities
struct SplitMix64
{
    uint64_t s;
    SplitMix64() : s (1) {}
    explicit SplitMix64 (uint64_t seed) : s (seed) {}
    uint64_t next()
    {
        uint64_t z = (s += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }
    double uni() { return (double) (next() >> 11) * (1.0 / 9007199254740992.0); }
    double bi()  { return uni() * 2.0 - 1.0; }
};

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void reset() { z1 = z2 = 0; }
    void setLowpass (double fs, double fc, double q = 0.7071)
    {
        const double w = 2.0 * M_PI * fc / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q), a0 = 1 + al;
        b0 = (1 - c) * 0.5 / a0; b1 = (1 - c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
    }
    void setHighpass (double fs, double fc, double q = 0.7071)
    {
        const double w = 2.0 * M_PI * fc / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q), a0 = 1 + al;
        b0 = (1 + c) * 0.5 / a0; b1 = -(1 + c) / a0; b2 = b0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
    }
    double process (double x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

inline double midiToHz (double m, double a4) { return a4 * std::pow (2.0, (m - 69.0) / 12.0); }
inline double hzToMidi (double f, double a4) { return 69.0 + 12.0 * std::log2 (f / a4); }

// ---------------------------------------------------------------- scales
enum Scale
{
    Chromatic, Major, NaturalMinor, HarmonicMinor, MelodicMinor, Dorian, Phrygian, Lydian,
    Mixolydian, Locrian, MajorPentatonic, MinorPentatonic, Blues, Gospel, Custom, NumScales
};

inline const char* const* scaleNames()
{
    static const char* names[] = { "Chromatic", "Major", "Natural Minor", "Harmonic Minor", "Melodic Minor",
                                   "Dorian", "Phrygian", "Lydian", "Mixolydian", "Locrian", "Major Pentatonic",
                                   "Minor Pentatonic", "Blues", "Gospel", "Custom (note grid)" };
    return names;
}

// Pitch-class mask relative to the key root (bit 0 = root).
inline uint16_t relativeScaleMask (int scale)
{
    auto m = [] (std::initializer_list<int> l) { uint16_t r = 0; for (int i : l) r |= (uint16_t) (1u << i); return r; };
    switch (scale)
    {
        case Major:            return m ({ 0, 2, 4, 5, 7, 9, 11 });
        case NaturalMinor:     return m ({ 0, 2, 3, 5, 7, 8, 10 });
        case HarmonicMinor:    return m ({ 0, 2, 3, 5, 7, 8, 11 });
        case MelodicMinor:     return m ({ 0, 2, 3, 5, 7, 9, 11 });
        case Dorian:           return m ({ 0, 2, 3, 5, 7, 9, 10 });
        case Phrygian:         return m ({ 0, 1, 3, 5, 7, 8, 10 });
        case Lydian:           return m ({ 0, 2, 4, 6, 7, 9, 11 });
        case Mixolydian:       return m ({ 0, 2, 4, 5, 7, 9, 10 });
        case Locrian:          return m ({ 0, 1, 3, 5, 6, 8, 10 });
        case MajorPentatonic:  return m ({ 0, 2, 4, 7, 9 });
        case MinorPentatonic:  return m ({ 0, 3, 5, 7, 10 });
        case Blues:            return m ({ 0, 3, 5, 6, 7, 10 });
        case Gospel:           return m ({ 0, 2, 3, 4, 5, 7, 9, 10 });
        default:               return 0x0FFF;
    }
}

// Absolute pitch-class mask (bit 0 = C). Custom uses the note grid as absolute pitch classes.
inline uint16_t absoluteScaleMask (int scale, int key, uint16_t customAbs)
{
    if (scale == Custom) return (customAbs & 0x0FFF) ? (uint16_t) (customAbs & 0x0FFF) : (uint16_t) 0x0FFF;
    const uint16_t rel = relativeScaleMask (scale);
    uint16_t abs = 0;
    for (int i = 0; i < 12; ++i)
        if (rel & (1u << i)) abs |= (uint16_t) (1u << ((i + key) % 12));
    return abs;
}

inline bool inMask (int note, uint16_t mask) { return (mask >> (((note % 12) + 12) % 12)) & 1u; }

inline int nearestInMask (double m, uint16_t mask)
{
    const int c = (int) std::lround (m);
    int best = c; double bestD = 1e9;
    for (int n = c - 7; n <= c + 7; ++n)
        if (inMask (n, mask))
        {
            const double d = std::abs (n - m);
            if (d < bestD - 1e-9) { bestD = d; best = n; }
        }
    return best;
}

// Move `steps` scale degrees from `note` (snapped into the scale first).
inline int diatonicStep (int note, int steps, uint16_t mask)
{
    int n = inMask (note, mask) ? note : nearestInMask (note, mask);
    const int dir = steps >= 0 ? 1 : -1;
    for (int k = 0; k < std::abs (steps); ++k)
    {
        int guard = 0;
        do { n += dir; } while (! inMask (n, mask) && ++guard < 13);
    }
    return n;
}

// Diatonic interval choices shown to the user.
struct IntervalChoice { const char* name; int steps; int semis; bool isOctave; };
inline const IntervalChoice* intervalChoices()
{
    static const IntervalChoice c[] = {
        { "-2 Oct", 0, -24, true }, { "-Oct", 0, -12, true }, { "-7th", -6, 0, false }, { "-6th", -5, 0, false },
        { "-5th", -4, 0, false },   { "-4th", -3, 0, false }, { "-3rd", -2, 0, false }, { "-2nd", -1, 0, false },
        { "Unison", 0, 0, true },   { "+2nd", 1, 0, false },  { "+3rd", 2, 0, false },  { "+4th", 3, 0, false },
        { "+5th", 4, 0, false },    { "+6th", 5, 0, false },  { "+7th", 6, 0, false },  { "+Oct", 0, 12, true },
        { "+2 Oct", 0, 24, true } };
    return c;
}
constexpr int numIntervalChoices = 17;

inline int applyInterval (int note, int choice, uint16_t mask)
{
    const auto& c = intervalChoices()[std::clamp (choice, 0, numIntervalChoices - 1)];
    return c.isOctave ? note + c.semis : diatonicStep (note, c.steps, mask);
}

// ---------------------------------------------------------------- parameters
constexpr int kVoices = 4;
constexpr int kMaxChoir = 8;
constexpr int kMaxHeld = 5;

enum class HarmonyMode { Diatonic = 0, Chromatic = 1, MidiChord = 2 };
enum class TargetMode { Scale = 0, Midi = 1 };

struct VoiceParams
{
    bool on = false;
    int interval = 10;      // index into intervalChoices
    int semis = 4;
    float levelDb = -3.0f;
    float pan = 0.0f;       // -1..1
    int octave = 0;
    float detuneCents = 0.0f;
    float formantSt = 0.0f;
    float delayMs = 0.0f;
    float flatten = 0.0f;   // 0..1 — 1 = ignore lead inflection (flat, fully corrected)
    float glideMs = 30.0f;
};

struct Params
{
    int key = 0, scale = Major, range = 4, targetMode = 0, harmonyMode = 0;
    uint16_t customMask = 0x0AB5; // C major
    float a4 = 440.0f;
    float retuneMs = 20.0f, amount = 1.0f, humanize = 0.0f, flexCents = 0.0f, naturalVibrato = 1.0f;
    float stabilityCents = 15.0f, sensitivity = 0.5f, sibilance = 0.5f;
    float transpose = 0.0f, leadFormantSt = 0.0f;
    float vibDepthCents = 0.0f, vibRateHz = 5.5f, vibDelayMs = 300.0f;
    bool leadOn = true, freeze = false;
    VoiceParams voice[kVoices];
    int choirSize = 1;
    float spread = 0.3f;
    uint64_t seed = 1;
};

inline void rangeHz (int range, double& lo, double& hi)
{
    switch (range)
    {
        case 0:  lo = 180; hi = 1200; break; // Soprano
        case 1:  lo = 140; hi = 900;  break; // Alto / Mezzo
        case 2:  lo = 95;  hi = 700;  break; // Tenor
        case 3:  lo = 65;  hi = 450;  break; // Baritone / Bass
        default: lo = 65;  hi = 1200; break; // Wide
    }
}

// ---------------------------------------------------------------- engine
class HarmonyEngine
{
public:
    struct DisplayPoint { float detMidi, outMidi; int note; bool voiced; float confidence; };

    static constexpr double kMinHz = 65.0;
    static constexpr double kLatencySeconds = 0.040;

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        latency = (int) std::ceil (kLatencySeconds * fs);
        pMax = fs / kMinHz;
        hCap = 1.5 * pMax;

        int ringNeeded = (int) (fs * 0.40) + 8;
        ringSize = 1; while (ringSize < ringNeeded) ringSize <<= 1;
        ringMask = ringSize - 1;
        raw.assign ((size_t) ringSize, 0.0f);
        ana.assign ((size_t) ringSize, 0.0f);

        D = std::max (1, (int) std::lround (fs / 11025.0));
        fsd = fs / D;
        decSize = 8192; decMask = decSize - 1;
        dec.assign ((size_t) decSize, 0.0f);
        hopDec = 64;
        yinBuf.assign (2048, 0.0);
        fineBuf.assign (256, 0.0);

        hpf.setHighpass (fs, 55.0);
        lp1.setLowpass (fs, std::min (1200.0, 0.4 * fs * 0.5)); lp2 = lp1;
        decLp1.setLowpass (fs, 0.4 * fsd); decLp2 = decLp1;
        sibHp.setHighpass (fs, 5000.0);

        display.reserve (4096);
        reset();
    }

    void reset()
    {
        std::fill (raw.begin(), raw.end(), 0.0f);
        std::fill (ana.begin(), ana.end(), 0.0f);
        std::fill (dec.begin(), dec.end(), 0.0f);
        hpf.reset(); lp1.reset(); lp2.reset(); decLp1.reset(); decLp2.reset(); sibHp.reset();
        now = 0; decCount = 0; decPhase = 0; hopCounter = 0;
        eTotal = eHf = 0.0;
        curPeriod = fs / 150.0; curVoiced = false; curConfidence = 0.0f;
        hist[0] = hist[1] = hist[2] = 0.0; histN = 0;
        markCount = 0; lastMarkPos = -1e18;
        at = AutoTuneState{};
        for (int i = 0; i < kHeldSlots; ++i) held[i] = false;
        leadGate = 0.0;
        lastDisplayPos = 0;
        lead = Stream{}; lead.isLead = true;
        configureStreams (true);
        display.clear();
    }

    int getLatencySamples() const { return latency; }
    double getSampleRate() const { return fs; }

    void setParams (const Params& p)
    {
        const bool reseed = p.seed != prm.seed || p.choirSize != prm.choirSize;
        prm = p;
        if (reseed) configureStreams (false);
    }

    void noteOn (int note)  { if (note >= 0 && note < kHeldSlots) held[note] = true; }
    void noteOff (int note) { if (note >= 0 && note < kHeldSlots) held[note] = false; }
    void allNotesOff()      { for (int i = 0; i < kHeldSlots; ++i) held[i] = false; }

    // Process one mono input sample; outputs dry (latency-aligned), lead, and stereo harmony bus.
    void processSample (float in, float& dryOut, float& leadOut, float& harmL, float& harmR)
    {
        pushInput (in);
        generateMarks();

        const double n = (double) now;
        dryOut = raw[(size_t) ((now - latency) & ringMask)];

        // lead (auto-tuned) with unvoiced / sibilant bypass to the dry signal
        float lv = renderStream (lead, n, -1, 0);
        {
            const Mark* m = nearestMark (dryCursor, n - latency);
            const double target = (m != nullptr && m->voiced) ? 1.0 : 0.0;
            const double coef = 1.0 - std::exp (-1.0 / (0.004 * fs));
            leadGate += (target - leadGate) * coef;
        }
        leadOut = prm.leadOn ? (float) (leadGate * lv + (1.0 - leadGate) * dryOut) : dryOut;

        harmL = harmR = 0.0f;
        const int choir = std::clamp (prm.choirSize, 1, kMaxChoir);
        for (int v = 0; v < kVoices; ++v)
        {
            const auto& vp = prm.voice[v];
            if (! vp.on) { for (int c = 0; c < kMaxChoir; ++c) choirStreams[v][c].clear(); continue; }
            const float vGain = (float) (std::pow (10.0, vp.levelDb / 20.0) / std::sqrt ((double) choir));
            for (int c = 0; c < choir; ++c)
            {
                auto& s = choirStreams[v][c];
                const float x = renderStream (s, n, v, c) * vGain;
                double pan = vp.pan + (choir > 1 ? (-1.0 + 2.0 * c / (choir - 1)) * 0.35 * (0.3 + prm.spread) : 0.0);
                pan = std::clamp (pan, -1.0, 1.0);
                const double a = (pan + 1.0) * 0.25 * M_PI;
                harmL += (float) (x * std::cos (a));
                harmR += (float) (x * std::sin (a));
            }
        }
        ++now;
    }

    // Display data (filled during processing; the host drains it after each block).
    std::vector<DisplayPoint> display;
    float lastDetMidi = 0.0f, lastOutMidi = 0.0f, lastCorrectionCents = 0.0f, lastConfidence = 0.0f;
    int lastNote = -1; bool lastVoiced = false;
    std::array<float, kVoices> lastVoiceMidi {};

    static constexpr int kHeldSlots = 128;

private:
    struct Mark
    {
        double pos = 0, period = 0;
        bool voiced = false;
        float detMidi = 0, leadMidi = 0;
        int harmBase = -1;
        float harmInflect = 0;
        uint16_t mask = 0x0FFF;
        uint8_t nHeld = 0;
        int8_t heldNotes[kMaxHeld] {};
    };

    struct Grain { double inC = 0, outC = 0, H = 1, gamma = 1; float gain = 0; bool active = false; };

    struct Stream
    {
        std::array<Grain, 24> g {};
        double nextOut = -1;
        uint64_t cursor = 0;
        bool isLead = false;
        double glide = -1; double lastSpawn = 0;
        double detuneR = 0, formantR = 0, delayR = 0;
        double drift = 0, driftTarget = 0, driftTimer = 0;
        SplitMix64 rng;
        void clear() { for (auto& x : g) x.active = false; nextOut = -1; glide = -1; }
    };

    struct AutoTuneState
    {
        bool prevVoiced = false;
        double fast = 0, slowA = 0, slowB = 0, offset = 0;
        int note = -1, frozen = -1;
        double heldTime = 0, vibPhase = 0, onsetTime = 0;
        float lastCorr = 0;
    };

    // ---- input + pitch detection
    void pushInput (float in)
    {
        raw[(size_t) (now & ringMask)] = in;
        const double h = hpf.process (in);
        const double a = lp2.process (lp1.process (h));
        ana[(size_t) (now & ringMask)] = (float) a;
        const double s = sibHp.process (in);
        eTotal += (double) in * in; eHf += s * s;

        const double d = decLp2.process (decLp1.process (h));
        if (++decPhase >= D)
        {
            decPhase = 0;
            dec[(size_t) (decCount & decMask)] = (float) d;
            ++decCount;
            if (++hopCounter >= hopDec) { hopCounter = 0; detect(); }
        }
    }

    void detect()
    {
        double lo, hi; rangeHz (prm.range, lo, hi);
        const int tauMax = std::min ((int) std::ceil (fsd / lo) + 2, (int) yinBuf.size() - 2);
        const int tauMin = std::max (2, (int) std::floor (fsd / hi));
        const int W = tauMax;
        const int hopFull = hopDec * D;
        const double rms = std::sqrt (eTotal / hopFull);
        const double hfRatio = eHf / (eTotal + 1e-12);
        eTotal = eHf = 0.0;
        if (decCount < (int64_t) (W + tauMax + 1)) return;

        const int64_t start = decCount - (W + tauMax);
        auto X = [&] (int64_t i) { return (double) dec[(size_t) (i & decMask)]; };

        double runSum = 0.0;
        yinBuf[0] = 1.0;
        for (int tau = 1; tau <= tauMax; ++tau)
        {
            double sum = 0.0;
            for (int j = 0; j < W; ++j) { const double df = X (start + j) - X (start + j + tau); sum += df * df; }
            runSum += sum;
            yinBuf[(size_t) tau] = runSum > 0 ? sum * tau / runSum : 1.0;
        }

        const double thr = 0.10 + 0.20 * prm.sensitivity;
        int best = -1;
        for (int tau = tauMin; tau < tauMax; ++tau)
            if (yinBuf[(size_t) tau] < thr)
            {
                while (tau + 1 < tauMax && yinBuf[(size_t) tau + 1] < yinBuf[(size_t) tau]) ++tau;
                best = tau; break;
            }
        double dmin = 1.0;
        if (best < 0)
        {
            for (int tau = tauMin; tau < tauMax; ++tau)
                if (yinBuf[(size_t) tau] < dmin) { dmin = yinBuf[(size_t) tau]; best = tau; }
        }
        else dmin = yinBuf[(size_t) best];

        const double gateDb = -40.0 - 30.0 * prm.sensitivity;
        const double sibThr = 0.60 - 0.45 * prm.sibilance;
        const bool loud = 20.0 * std::log10 (rms + 1e-12) > gateDb;
        const bool voiced = best > 0 && dmin < thr && loud && hfRatio < sibThr;

        curConfidence = (float) std::clamp (1.0 - dmin, 0.0, 1.0);
        if (! voiced) { curVoiced = false; histN = 0; return; }

        // parabolic interpolation on the decimated CMNDF
        double tauD = best;
        if (best > 1 && best + 1 <= tauMax)
        {
            const double y0 = yinBuf[(size_t) best - 1], y1 = yinBuf[(size_t) best], y2 = yinBuf[(size_t) best + 1];
            const double den = y0 - 2 * y1 + y2;
            if (std::abs (den) > 1e-12) tauD += std::clamp (0.5 * (y0 - y2) / den, -0.5, 0.5);
        }

        // full-rate refinement around tauD * D
        double period = tauD * D;
        if (D > 1)
        {
            const int c = (int) std::lround (period);
            const int r = D + 1;
            const int Wf = std::min ((int) std::lround (period * 2.0), (int) (pMax * 2.0));
            const int64_t s0 = now - (Wf + c + r) - 1;
            if (s0 > 0 && 2 * r + 1 <= (int) fineBuf.size())
            {
                auto A = [&] (int64_t i) { return (double) ana[(size_t) (i & ringMask)]; };
                int bi = -1; double bv = 1e300;
                for (int k = -r; k <= r; ++k)
                {
                    const int tau = c + k; double sum = 0.0;
                    if (tau < 2) { fineBuf[(size_t) (k + r)] = 1e300; continue; }
                    for (int j = 0; j < Wf; ++j) { const double df = A (s0 + j) - A (s0 + j + tau); sum += df * df; }
                    fineBuf[(size_t) (k + r)] = sum;
                    if (sum < bv) { bv = sum; bi = k + r; }
                }
                if (bi > 0 && bi < 2 * r)
                {
                    const double y0 = fineBuf[(size_t) bi - 1], y1 = fineBuf[(size_t) bi], y2 = fineBuf[(size_t) bi + 1];
                    const double den = y0 - 2 * y1 + y2;
                    double off = 0; if (std::abs (den) > 1e-18) off = std::clamp (0.5 * (y0 - y2) / den, -0.5, 0.5);
                    period = (c + (bi - r)) + off;
                }
                else if (bi >= 0) period = c + (bi - r);
            }
        }

        // octave-error suppression: median of the last three estimates
        hist[histN % 3] = period; ++histN;
        if (histN >= 3)
        {
            double a = hist[0], b = hist[1], c = hist[2];
            const double med = std::max (std::min (a, b), std::min (std::max (a, b), c));
            if (std::abs (period / med - 1.0) > 0.3) period = med;
        }
        curPeriod = std::clamp (period, fs / hi, fs / lo);
        curVoiced = true;
    }

    // ---- pitch marks + auto-tune (one decision per pitch period)
    void generateMarks()
    {
        const double P = curVoiced ? curPeriod : fs / 150.0;
        const double limit = (double) now - P * 0.25 - 1.0;
        if (lastMarkPos < (double) now - 2.0 * pMax - P) lastMarkPos = limit - P;

        while (lastMarkPos + P <= limit)
        {
            double pos = lastMarkPos + P;
            if (curVoiced)
            {
                // snap to the local positive peak (glottal-pulse proxy) for pitch-synchronous marks
                const int64_t a = (int64_t) std::floor (pos - P * 0.25), b = (int64_t) std::ceil (pos + P * 0.25);
                double bv = -1e30; int64_t bi = (int64_t) pos;
                for (int64_t i = a; i <= b && i < now; ++i)
                {
                    const double v = ana[(size_t) (i & ringMask)];
                    if (v > bv) { bv = v; bi = i; }
                }
                pos = std::max ((double) bi, lastMarkPos + P * 0.5);
            }
            const double dt = (pos - lastMarkPos) / fs;
            lastMarkPos = pos;

            Mark m;
            m.pos = pos; m.period = P; m.voiced = curVoiced;
            m.detMidi = (float) hzToMidi (fs / P, prm.a4);
            m.mask = absoluteScaleMask (prm.scale, prm.key, prm.customMask);
            m.nHeld = 0;
            for (int k = kHeldSlots - 1; k >= 0 && m.nHeld < kMaxHeld; --k)
                if (held[k]) m.heldNotes[m.nHeld++] = (int8_t) k;
            autoTune (m, std::clamp (dt, 0.0, 0.1));
            marks[(size_t) (markCount & (kMarkRing - 1))] = m;
            ++markCount;

            if (pos - lastDisplayPos >= 0.005 * fs)
            {
                lastDisplayPos = pos;
                if (display.size() < display.capacity())
                    display.push_back ({ m.detMidi, m.leadMidi, m.harmBase, m.voiced, curConfidence });
            }
        }
    }

    void autoTune (Mark& m, double dt)
    {
        auto& s = at;
        if (! m.voiced)
        {
            s.prevVoiced = false; s.heldTime = 0; s.onsetTime = 0;
            m.leadMidi = m.detMidi; m.harmBase = prm.freeze ? s.frozen : -1; m.harmInflect = 0;
            lastVoiced = false;
            return;
        }
        const double det = m.detMidi;
        auto onePole = [dt] (double& st, double x, double tau) { st += (x - st) * (tau <= 0 ? 1.0 : 1.0 - std::exp (-dt / tau)); };

        if (! s.prevVoiced)
        {
            s.fast = s.slowA = s.slowB = det; s.note = -1; s.heldTime = 0; s.onsetTime = 0;
        }
        onePole (s.fast, det, 0.025);
        onePole (s.slowA, det, 0.08);
        onePole (s.slowB, s.slowA, 0.08);

        // choose target note (scale or held MIDI notes), with hysteresis
        int note;
        const bool midiTarget = prm.targetMode == (int) TargetMode::Midi && m.nHeld > 0;
        if (midiTarget)
        {
            note = m.heldNotes[0]; double bd = 1e9;
            for (int k = 0; k < m.nHeld; ++k)
            {
                // compare by pitch class so the singer's octave is kept
                int n = m.heldNotes[k];
                n += 12 * (int) std::lround ((s.fast - n) / 12.0);
                const double d = std::abs (n - s.fast);
                if (d < bd) { bd = d; note = n; }
            }
        }
        else
        {
            note = nearestInMask (s.fast, m.mask);
            if (s.note >= 0 && inMask (s.note, m.mask)
                && std::abs (s.fast - s.note) < 0.5 + prm.stabilityCents / 100.0)
                note = s.note;
        }
        if (note != s.note) { s.heldTime = 0; s.onsetTime = 0; }
        s.note = note;
        s.heldTime += dt; s.onsetTime += dt;

        const double center = s.slowB;
        const double dv = center + (det - center) * prm.naturalVibrato;
        double desired = (note - dv) * prm.amount;
        if (prm.flexCents > 0.0f && std::abs (s.fast - note) * 100.0 > prm.flexCents) desired = 0.0;

        const double tau = (prm.retuneMs / 1000.0) * (1.0 + 4.0 * prm.humanize * std::min (1.0, s.heldTime / 0.25));
        if (! s.prevVoiced) s.offset = desired; else onePole (s.offset, desired, tau);

        double corrected = dv + s.offset;

        // synthetic vibrato with onset delay
        s.vibPhase += 2.0 * M_PI * prm.vibRateHz * dt;
        if (s.vibPhase > 2.0 * M_PI) s.vibPhase -= 2.0 * M_PI;
        const double ramp = std::clamp ((s.onsetTime - prm.vibDelayMs / 1000.0) / 0.2, 0.0, 1.0);
        corrected += prm.vibDepthCents / 100.0 * std::sin (s.vibPhase) * ramp;

        m.leadMidi = (float) (corrected + prm.transpose);
        if (prm.freeze && s.frozen >= 0) { m.harmBase = s.frozen; m.harmInflect = 0.0f; }
        else { m.harmBase = note; m.harmInflect = (float) (corrected - note); s.frozen = note; }
        s.prevVoiced = true;

        lastDetMidi = (float) det; lastOutMidi = m.leadMidi; lastNote = note; lastVoiced = true;
        lastCorrectionCents = (float) ((corrected - det) * 100.0);
        lastConfidence = curConfidence;
    }

    const Mark* nearestMark (uint64_t& cursor, double t) const
    {
        if (markCount == 0) return nullptr;
        const uint64_t oldest = markCount > kMarkRing ? markCount - kMarkRing : 0;
        if (cursor < oldest) cursor = oldest;
        if (cursor >= markCount) cursor = markCount - 1;
        while (cursor + 1 < markCount && marks[(size_t) ((cursor + 1) & (kMarkRing - 1))].pos <= t) ++cursor;
        const Mark& a = marks[(size_t) (cursor & (kMarkRing - 1))];
        if (cursor + 1 < markCount)
        {
            const Mark& b = marks[(size_t) ((cursor + 1) & (kMarkRing - 1))];
            if (std::abs (b.pos - t) < std::abs (a.pos - t)) return &b;
        }
        return &a;
    }

    // ---- PSOLA synthesis
    float readCubic (double pos) const
    {
        const double fl = std::floor (pos);
        const int64_t i = (int64_t) fl;
        const double f = pos - fl;
        auto R = [&] (int64_t k) { return (double) raw[(size_t) (k & ringMask)]; };
        const double y0 = R (i - 1), y1 = R (i), y2 = R (i + 1), y3 = R (i + 2);
        const double c1 = 0.5 * (y2 - y0), c2 = y0 - 2.5 * y1 + 2 * y2 - 0.5 * y3, c3 = 0.5 * (y3 - y0) + 1.5 * (y1 - y2);
        return (float) (((c3 * f + c2) * f + c1) * f + y1);
    }

    void spawnGrain (Stream& s, int v, int c)
    {
        const double delay = s.isLead ? 0.0 : (prm.voice[v].delayMs / 1000.0 + s.delayR * prm.spread * 0.025) * fs;
        const double tIn = s.nextOut - latency - delay;
        const Mark* m = nearestMark (s.cursor, tIn);
        if (m == nullptr) { s.nextOut += fs / 150.0; return; }

        const double P = m->period;
        double tgt = m->detMidi, formSt = 0.0; float gain = 1.0f;
        if (s.isLead)
        {
            if (m->voiced && prm.leadOn) tgt = m->leadMidi;
            formSt = prm.leadFormantSt;
        }
        else
        {
            const auto& vp = prm.voice[v];
            int hn = -1;
            if (m->voiced)
            {
                if (prm.harmonyMode == (int) HarmonyMode::MidiChord) { if (m->nHeld > v) hn = m->heldNotes[v]; }
                else if (m->harmBase >= 0)
                    hn = prm.harmonyMode == (int) HarmonyMode::Chromatic ? m->harmBase + vp.semis
                                                                         : applyInterval (m->harmBase, vp.interval, m->mask);
            }
            if (hn < 0) { gain = 0.0f; s.glide = -1; }
            else
            {
                const double dtS = std::max (0.0, (s.nextOut - s.lastSpawn) / fs);
                if (s.glide < 0) s.glide = hn;
                else s.glide += (hn - s.glide) * (vp.glideMs <= 0 ? 1.0 : 1.0 - std::exp (-dtS * 1000.0 / vp.glideMs));
                // slow random pitch drift (humanisation), seeded
                s.driftTimer -= dtS;
                if (s.driftTimer <= 0) { s.driftTarget = s.rng.bi(); s.driftTimer = 0.15 + 0.35 * s.rng.uni(); }
                s.drift += (s.driftTarget - s.drift) * (1.0 - std::exp (-dtS / 0.2));
                const double cents = vp.detuneCents + prm.spread * (15.0 * s.detuneR + 10.0 * s.drift);
                tgt = s.glide + m->harmInflect * (1.0 - vp.flatten) + 12.0 * vp.octave + cents / 100.0;
                formSt = vp.formantSt + prm.spread * 1.0 * s.formantR;
                if (c == 0) lastVoiceMidi[(size_t) v] = (float) (s.glide + 12.0 * vp.octave);
            }
        }
        s.lastSpawn = s.nextOut;

        const double beta = std::clamp (std::pow (2.0, (tgt - m->detMidi) / 12.0), 0.25, 4.0);
        const double gamma = std::clamp (std::pow (2.0, formSt / 12.0), 0.5, 2.0);
        const double S = P / beta;
        const double H = std::max (4.0, std::min ({ P / gamma, 1.5 * P, hCap }));

        if (gain > 0.0f)
        {
            for (auto& g : s.g)
                if (! g.active)
                {
                    g.active = true; g.inC = m->pos; g.outC = s.nextOut; g.H = H; g.gamma = gamma;
                    g.gain = (float) std::clamp (std::sqrt (S / H), 0.25, 1.5);
                    break;
                }
        }
        s.nextOut += std::max (S, 2.0);
    }

    float renderStream (Stream& s, double n, int v, int c)
    {
        if (s.nextOut < 0 || s.nextOut < n - 2.0 * hCap) { s.clear(); s.nextOut = n; }
        int guard = 0;
        while (s.nextOut <= n + hCap && ++guard < 64) spawnGrain (s, v, c);

        double acc = 0.0;
        for (auto& g : s.g)
        {
            if (! g.active) continue;
            const double rel = n - g.outC;
            if (rel >= g.H) { g.active = false; continue; }
            if (rel <= -g.H) continue;
            const double w = 0.5 * (1.0 + std::cos (M_PI * rel / g.H));
            acc += w * g.gain * readCubic (g.inC + rel * g.gamma);
        }
        return (float) acc;
    }

    void configureStreams (bool hard)
    {
        for (int v = 0; v < kVoices; ++v)
            for (int c = 0; c < kMaxChoir; ++c)
            {
                auto& s = choirStreams[v][c];
                if (hard) s = Stream{};
                SplitMix64 r (prm.seed * 1000003ULL + (uint64_t) ((unsigned) v * 97u + (unsigned) c * 13u + 1u));
                s.rng = SplitMix64 (r.next());
                // sub-voice 0 of each part stays centred; the others get their own fingerprint
                const double k = (c == 0) ? 0.35 : 1.0;
                s.detuneR = r.bi() * k; s.formantR = r.bi() * k; s.delayR = r.uni() * k;
                s.drift = 0; s.driftTarget = 0; s.driftTimer = 0;
            }
    }

    // state
    double fs = 44100.0, fsd = 11025.0, pMax = 678.0, hCap = 1000.0;
    int latency = 1764;
    int ringSize = 0; int64_t ringMask = 0;
    std::vector<float> raw, ana, dec;
    std::vector<double> yinBuf, fineBuf;
    int D = 4, decSize = 8192; int64_t decMask = 8191;
    int hopDec = 64, decPhase = 0, hopCounter = 0;
    int64_t now = 0, decCount = 0;
    double eTotal = 0, eHf = 0;
    Biquad hpf, lp1, lp2, decLp1, decLp2, sibHp;

    double curPeriod = 294.0; bool curVoiced = false; float curConfidence = 0.0f;
    double hist[3] {}; int histN = 0;

    static constexpr uint64_t kMarkRing = 4096;
    std::array<Mark, kMarkRing> marks {};
    uint64_t markCount = 0, dryCursor = 0;
    double lastMarkPos = -1e18, lastDisplayPos = 0;
    AutoTuneState at;
    bool held[kHeldSlots] {};
    double leadGate = 0.0;

    Params prm;
    Stream lead;
    Stream choirStreams[kVoices][kMaxChoir];
};

} // namespace hf
