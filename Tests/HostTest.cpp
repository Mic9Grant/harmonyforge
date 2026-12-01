// © 2026 Danvion Michael Grant — all rights reserved
// Harmony Forge — host test: runs the real processor + editor like a DAW would.
#include <juce_audio_utils/juce_audio_utils.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

static int failures = 0;
static void check (bool ok, const juce::String& what)
{
    std::printf ("  %s  %s\n", ok ? "PASS" : "FAIL", what.toRawUTF8());
    if (! ok) ++failures;
}

struct FakePlayHead : juce::AudioPlayHead
{
    double bpm = 120.0, ppq = 0.0; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (playing);
        return p;
    }
};

static constexpr double fs = 44100.0;
static constexpr int block = 512;

static float voiceSample (double hz, int i, double vibCents = 0.0, double vibHz = 5.5)
{
    const double ph = 2 * M_PI * hz * i / fs + (vibCents > 0 ? (vibCents / 1200.0 * std::log (2.0)) * hz / vibHz * std::sin (2 * M_PI * vibHz * i / fs) * 1.0 : 0.0);
    double s = 0; for (int h = 1; h <= 10; ++h) s += std::sin (h * ph) / (h * 1.3);
    return (float) (0.2 * s);
}

// Renders `secs` of a tone through the processor; returns stereo output. MIDI notes: (sample, note, on).
struct MidiEv { int sample, note; bool on; };
static juce::AudioBuffer<float> run (HarmonyForgeProcessor& p, double hz, double secs, std::vector<MidiEv> midi = {}, double vib = 0.0)
{
    FakePlayHead ph;
    p.setPlayHead (&ph);
    const int total = (int) (fs * secs);
    juce::AudioBuffer<float> out (2, total);
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = std::min (block, total - pos);
        juce::AudioBuffer<float> buf (2, n);
        for (int i = 0; i < n; ++i) { const float x = hz > 0 ? voiceSample (hz, pos + i, vib) : 0.0f; buf.setSample (0, i, x); buf.setSample (1, i, x); }
        juce::MidiBuffer mb;
        for (auto& e : midi)
            if (e.sample >= pos && e.sample < pos + n)
                mb.addEvent (e.on ? juce::MidiMessage::noteOn (1, e.note, (juce::uint8) 100) : juce::MidiMessage::noteOff (1, e.note), e.sample - pos);
        p.processBlock (buf, mb);
        for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, pos, buf, ch, 0, n);
        ph.ppq += n / fs * ph.bpm / 60.0;
    }
    p.setPlayHead (nullptr);
    return out;
}

static double estimateHz (const float* x, int len, double lo = 60, double hi = 1500)
{
    const int tMin = (int) (fs / hi), tMax = (int) (fs / lo);
    std::vector<double> d ((size_t) tMax + 2, 0.0); double run = 0; int best = -1;
    for (int t = 1; t <= tMax; ++t)
    {
        double s = 0; for (int j = 0; j < len; ++j) { const double df = x[j] - x[j + t]; s += df * df; }
        run += s; d[(size_t) t] = run > 0 ? s * t / run : 1;
    }
    for (int t = tMin; t < tMax; ++t) if (d[(size_t) t] < 0.2) { while (t + 1 < tMax && d[(size_t) t + 1] < d[(size_t) t]) ++t; best = t; break; }
    if (best < 0) return 0;
    const double y0 = d[(size_t) best - 1], y1 = d[(size_t) best], y2 = d[(size_t) best + 1], den = y0 - 2 * y1 + y2;
    return fs / (best + (std::abs (den) > 1e-12 ? 0.5 * (y0 - y2) / den : 0));
}

static double cents (double a, double b) { return 1200.0 * std::log2 (a / b); }

static void setP (HarmonyForgeProcessor& p, const juce::String& id, float v)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

static void soloLead (HarmonyForgeProcessor& p)
{
    for (int v = 1; v <= 4; ++v) setP (p, "v" + juce::String (v) + "on", 0);
    setP (p, "revMix", 0);
}

static std::unique_ptr<HarmonyForgeProcessor> make()
{
    auto p = std::make_unique<HarmonyForgeProcessor>();
    p->setPlayConfigDetails (2, 2, fs, block);
    p->prepareToPlay (fs, block);
    return p;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;

    juce::String snapshotPath, aboutPath;
    for (int i = 1; i + 1 < argc; ++i)
    {
        if (juce::String (argv[i]) == "--snapshot") snapshotPath = argv[i + 1];
        if (juce::String (argv[i]) == "--about") aboutPath = argv[i + 1];
    }

    std::printf ("Harmony Forge host test\n");

    // 1. Latency reporting + exact sample alignment of the bypassed lead
    {
        auto p = make();
        check (p->getLatencySamples() == 1764, "reports latency of 1764 samples (40.0 ms) to the host: " + juce::String (p->getLatencySamples()));
        soloLead (*p); setP (*p, "leadOn", 0);
        auto out = run (*p, 220.0, 1.0);
        double maxErr = 0;
        for (int i = 1764; i < out.getNumSamples(); ++i)
            maxErr = std::max (maxErr, (double) std::abs (out.getSample (0, i) - voiceSample (220.0, i - 1764)));
        check (maxErr < 1e-6, "auto-tune off: output = input delayed by exactly 1764 samples (max err " + juce::String (maxErr, 9) + ")");
    }

    // 2. Auto-tune pulls 226 Hz down to A3 (220 Hz)
    {
        auto p = make(); soloLead (*p);
        setP (*p, "scale", hf::Chromatic); setP (*p, "retune", 0); setP (*p, "natvib", 0);
        auto out = run (*p, 226.0, 1.5);
        const double f = estimateHz (out.getReadPointer (0) + 44100, 8192);
        check (std::abs (cents (f, 220.0)) < 8, "hard tune: 226 Hz sung -> " + juce::String (f, 2) + " Hz out (A3 = 220)");
    }

    // 3. Retune speed: slow retune keeps the singer's vibrato, fast retune flattens it
    {
        auto vibSpread = [] (float retune)
        {
            auto p = make(); soloLead (*p);
            setP (*p, "scale", hf::Chromatic); setP (*p, "retune", retune);
            auto out = run (*p, 220.0, 2.0, {}, 60.0);
            double lo = 1e9, hi = 0;
            for (int s = 44100; s + 2048 + 1000 < out.getNumSamples(); s += 441)
            {
                const double f = estimateHz (out.getReadPointer (0) + s, 1024, 150, 400);
                if (f > 0) { lo = std::min (lo, f); hi = std::max (hi, f); }
            }
            return cents (hi, lo);
        };
        const double fast = vibSpread (0), slow = vibSpread (400);
        check (slow > 60 && fast < slow * 0.4, "vibrato kept at 400 ms retune (" + juce::String (slow, 1) + " c wide), flattened at 0 ms (" + juce::String (fast, 1) + " c)");
    }

    // 4. Diatonic harmony: E4 in A minor, +3rd -> G4
    {
        auto p = make();
        setP (*p, "key", 9); setP (*p, "scale", hf::NaturalMinor); setP (*p, "revMix", 0); setP (*p, "leadLevel", -60);
        setP (*p, "v2on", 0); setP (*p, "v1on", 1); setP (*p, "v1interval", 10); setP (*p, "v1pan", 0); setP (*p, "v1detune", 0); setP (*p, "spread", 0);
        auto out = run (*p, 329.63, 1.5);
        const double f = estimateHz (out.getReadPointer (0) + 44100, 8192);
        check (std::abs (cents (f, 392.0)) < 10, "A minor, E4 + 3rd -> " + juce::String (f, 2) + " Hz (G4 = 392.00)");
    }

    // 5. MIDI chord mode with sample-accurate note-on inside a block
    {
        auto p = make();
        setP (*p, "harmMode", 2); setP (*p, "revMix", 0); setP (*p, "leadLevel", -60); setP (*p, "spread", 0);
        setP (*p, "v1on", 1); setP (*p, "v1pan", 0); setP (*p, "v1detune", 0); setP (*p, "v2on", 0);
        auto out = run (*p, 220.0, 1.5, { { 300, 64, true } });
        const double f = estimateHz (out.getReadPointer (0) + 44100, 8192);
        check (std::abs (cents (f, 329.63)) < 10, "MIDI note E4 (sent at sample 300) -> harmony " + juce::String (f, 2) + " Hz");
        double early = 0;
        for (int i = 0; i < 1764 + 300 - 64; ++i) early = std::max (early, (double) std::abs (out.getSample (0, i)));
        check (early == 0.0, "no harmony output before the MIDI note reaches the output (note at 300 + latency 1764)");
    }

    // 6. Every style preset: finite, audible, under the -0.3 dBFS ceiling
    {
        bool allOk = true; juce::String worst;
        for (int s = 0; s < HarmonyForgeProcessor::styleNames().size(); ++s)
        {
            auto p = make(); p->applyStyle (s);
            setP (*p, "output", 12.0f);
            auto out = run (*p, 196.0, 1.0, {}, 30.0);
            float pk = 0; bool finite = true;
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < out.getNumSamples(); ++i) { const float x = out.getSample (ch, i); finite &= std::isfinite (x); pk = std::max (pk, std::abs (x)); }
            const bool ok = finite && pk > 0.05f && pk <= 0.9661f;
            if (! ok) { allOk = false; worst += HarmonyForgeProcessor::styleNames()[s] + " (peak " + juce::String (pk) + ") "; }
        }
        check (allOk, "all " + juce::String (HarmonyForgeProcessor::styleNames().size()) + " styles at +12 dB output: finite, audible, limited to -0.3 dBFS " + worst);
    }

    // 7. Same seed -> identical output; different seed -> different choir
    {
        auto a = make(), b = make(), c = make();
        for (auto* p : { a.get(), b.get(), c.get() }) { p->applyStyle (3); }
        setP (*c, "seed", 42);
        auto oa = run (*a, 220.0, 1.0), ob = run (*b, 220.0, 1.0), oc = run (*c, 220.0, 1.0);
        bool same = true, diff = false;
        for (int i = 0; i < oa.getNumSamples(); ++i)
        {
            same &= oa.getSample (0, i) == ob.getSample (0, i) && oa.getSample (1, i) == ob.getSample (1, i);
            diff |= oa.getSample (0, i) != oc.getSample (0, i);
        }
        check (same, "Gospel Choir style, same seed -> bit-identical output");
        check (diff, "different seed -> different choir fingerprint");
    }

    // 8. State save / restore
    {
        auto a = make();
        a->applyStyle (6);
        setP (*a, "key", 7); setP (*a, "scale", hf::Dorian); setP (*a, "retune", 123); setP (*a, "v3formant", -4.5f); setP (*a, "note3", 1);
        juce::MemoryBlock mb; a->getStateInformation (mb);
        auto b = make(); b->setStateInformation (mb.getData(), (int) mb.getSize());
        bool same = true; int count = 0;
        for (auto* prm : a->getParameters())
            if (auto* wp = dynamic_cast<juce::RangedAudioParameter*> (prm))
            {
                ++count;
                same &= std::abs (wp->getValue() - b->apvts.getParameter (wp->getParameterID())->getValue()) < 1e-6f;
            }
        check (same && count > 80, "state save/restore round-trips all " + juce::String (count) + " parameters");
    }

    // 9. Silence in -> silence out (no phantom voices), mono layout supported
    {
        auto p = make(); p->applyStyle (6);
        auto out = run (*p, 0.0, 1.0);
        check (out.getMagnitude (0, out.getNumSamples()) == 0.0f, "silence in -> silence out with 32-voice cinematic choir");
        juce::AudioProcessor::BusesLayout mono;
        mono.inputBuses.add (juce::AudioChannelSet::mono()); mono.outputBuses.add (juce::AudioChannelSet::stereo());
        check (p->checkBusesLayoutSupported (mono), "mono-in / stereo-out layout supported (FL mixer inserts)");
    }

    // 10. Editor builds; snapshot
    {
        auto p = make();
        p->applyStyle (3);
        setP (*p, "key", 9); setP (*p, "scale", hf::NaturalMinor); setP (*p, "vibDepth", 15);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
        check (ed != nullptr && ed->getWidth() == 1200 && ed->getHeight() == 712, "editor opens at 1200 x 712");
        // sing a little melody so the graph has something to show
        const double notes[] = { 220.0, 246.94, 261.63, 293.66, 329.63, 293.66, 261.63 };
        for (double hz : notes) { run (*p, hz * 1.008, 0.4, {}, 40.0); dynamic_cast<HarmonyForgeEditor*> (ed.get())->refreshForTest(); }
        if (snapshotPath.isNotEmpty())
        {
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            juce::File f (snapshotPath); f.deleteFile();
            juce::FileOutputStream os (f); juce::PNGImageFormat png;
            check (png.writeImageToStream (img, os), "snapshot written to " + snapshotPath);
        }
        if (aboutPath.isNotEmpty())
        {
            dynamic_cast<HarmonyForgeEditor*> (ed.get())->showAbout (true);
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            juce::File f (aboutPath); f.deleteFile();
            juce::FileOutputStream os (f); juce::PNGImageFormat png;
            check (png.writeImageToStream (img, os), "About panel snapshot written to " + aboutPath);
        }
    }

    std::printf (failures ? "\n%d FAILURE(S)\n" : "\nALL HOST TESTS PASSED\n", failures);
    return failures ? 1 : 0;
}
