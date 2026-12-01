// © 2026 Danvion Michael Grant — all rights reserved
// Harmony Forge — audio processor.
#include "PluginProcessor.h"
#include "PluginEditor.h"

using APF = juce::AudioParameterFloat;
using APC = juce::AudioParameterChoice;
using APB = juce::AudioParameterBool;
using APFA = juce::AudioParameterFloatAttributes;

namespace
{
juce::String vid (int v, const char* name) { return "v" + juce::String (v + 1) + name; }

APFA fmt (std::function<juce::String (float)> f) { return APFA().withStringFromValueFunction ([f] (float v, int) { return f (v); }); }
juce::String signedStr (float v, int dp) { return (v > 0 ? "+" : "") + juce::String (v, dp); }

juce::StringArray keyNames() { return { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; }

float dbToGain (float db) { return db <= -59.9f ? 0.0f : juce::Decibels::decibelsToGain (db); }

const int defaultIntervals[hf::kVoices] = { 10, 12, 6, 1 };     // +3rd, +5th, -3rd, -Oct
const int defaultSemis[hf::kVoices] = { 4, 7, -5, -12 };
const float defaultPans[hf::kVoices] = { -40.0f, 40.0f, -70.0f, 70.0f };
const float defaultDelays[hf::kVoices] = { 0.0f, 8.0f, 14.0f, 20.0f };
const float defaultDetune[hf::kVoices] = { -4.0f, 4.0f, -7.0f, 7.0f };
} // namespace

juce::String HarmonyForgeProcessor::noteName (int midi)
{
    if (midi < 0) return "--";
    return keyNames()[midi % 12] + juce::String (midi / 12 - 1);
}

juce::AudioProcessorValueTreeState::ParameterLayout HarmonyForgeProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto pid = [] (const juce::String& s) { return juce::ParameterID { s, 1 }; };
    auto ms   = [] (float v) { return juce::String (juce::roundToInt (v)) + " ms"; };
    auto pct  = [] (float v) { return juce::String (juce::roundToInt (v)) + " %"; };
    auto cts  = [] (float v) { return signedStr (std::round (v), 0) + " c"; };
    auto st   = [] (float v) { return signedStr (std::round (v * 10.0f) / 10.0f, 1) + " st"; };
    auto db   = [] (float v) { return v <= -59.9f ? juce::String ("Off") : signedStr (std::round (v * 10.0f) / 10.0f, 1) + " dB"; };

    juce::StringArray scales;
    for (int i = 0; i < hf::NumScales; ++i) scales.add (hf::scaleNames()[i]);

    // ---- pitch / auto-tune
    l.add (std::make_unique<APC> (pid ("key"), "Key", keyNames(), 0));
    l.add (std::make_unique<APC> (pid ("scale"), "Scale", scales, (int) hf::Major));
    l.add (std::make_unique<APC> (pid ("range"), "Input Range", juce::StringArray { "Soprano", "Alto / Mezzo", "Tenor", "Baritone / Bass", "Wide" }, 4));
    l.add (std::make_unique<APC> (pid ("target"), "Target Notes", juce::StringArray { "Scale", "MIDI Notes" }, 0));
    l.add (std::make_unique<APF> (pid ("a4"), "A4 Reference", juce::NormalisableRange<float> (415.0f, 466.0f, 0.1f), 440.0f,
                                  fmt ([] (float v) { return juce::String (v, 1) + " Hz"; })));
    l.add (std::make_unique<APF> (pid ("retune"), "Retune Speed", juce::NormalisableRange<float> (0.0f, 400.0f, 1.0f, 0.4f), 20.0f, fmt (ms)));
    l.add (std::make_unique<APF> (pid ("amount"), "Correction Amount", juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 100.0f, fmt (pct)));
    l.add (std::make_unique<APF> (pid ("humanize"), "Humanize", juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 0.0f, fmt (pct)));
    l.add (std::make_unique<APF> (pid ("flex"), "Flex-Tune", juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 0.0f,
                                  fmt ([] (float v) { return v < 0.5f ? juce::String ("Off") : juce::String (juce::roundToInt (v)) + " c"; })));
    l.add (std::make_unique<APF> (pid ("natvib"), "Natural Vibrato", juce::NormalisableRange<float> (0.0f, 200.0f, 1.0f), 100.0f, fmt (pct)));
    l.add (std::make_unique<APF> (pid ("stability"), "Note Stability", juce::NormalisableRange<float> (0.0f, 50.0f, 1.0f), 15.0f,
                                  fmt ([] (float v) { return juce::String (juce::roundToInt (v)) + " c"; })));
    l.add (std::make_unique<APF> (pid ("sens"), "Tracking Sensitivity", juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 50.0f, fmt (pct)));
    l.add (std::make_unique<APF> (pid ("sib"), "Sibilance Bypass", juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 50.0f, fmt (pct)));
    l.add (std::make_unique<APF> (pid ("transpose"), "Lead Transpose", juce::NormalisableRange<float> (-12.0f, 12.0f, 1.0f), 0.0f, fmt (st)));
    l.add (std::make_unique<APF> (pid ("leadFormant"), "Lead Formant", juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, fmt (st)));
    l.add (std::make_unique<APF> (pid ("vibDepth"), "Vibrato Depth", juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 0.0f,
                                  fmt ([] (float v) { return juce::String (juce::roundToInt (v)) + " c"; })));
    l.add (std::make_unique<APF> (pid ("vibRate"), "Vibrato Rate", juce::NormalisableRange<float> (3.0f, 8.0f, 0.1f), 5.5f,
                                  fmt ([] (float v) { return juce::String (v, 1) + " Hz"; })));
    l.add (std::make_unique<APF> (pid ("vibDelay"), "Vibrato Delay", juce::NormalisableRange<float> (0.0f, 1000.0f, 1.0f), 300.0f, fmt (ms)));
    l.add (std::make_unique<APB> (pid ("leadOn"), "Lead Auto-Tune On", true));
    l.add (std::make_unique<APB> (pid ("freeze"), "Harmony Freeze", false));
    const bool cMajor[12] = { true, false, true, false, true, true, false, true, false, true, false, true };
    for (int i = 0; i < 12; ++i)
        l.add (std::make_unique<APB> (pid ("note" + juce::String (i)), "Custom Note " + keyNames()[i], cMajor[i]));

    // ---- harmony voices
    l.add (std::make_unique<APC> (pid ("harmMode"), "Harmony Mode", juce::StringArray { "Diatonic (scale)", "Chromatic (semitones)", "MIDI Chord" }, 0));
    juce::StringArray intervals;
    for (int i = 0; i < hf::numIntervalChoices; ++i) intervals.add (hf::intervalChoices()[i].name);
    for (int v = 0; v < hf::kVoices; ++v)
    {
        const juce::String n = "Voice " + juce::String (v + 1) + " ";
        l.add (std::make_unique<APB> (pid (vid (v, "on")), n + "On", v < 2));
        l.add (std::make_unique<APC> (pid (vid (v, "interval")), n + "Interval", intervals, defaultIntervals[v]));
        l.add (std::make_unique<APF> (pid (vid (v, "semis")), n + "Semitones", juce::NormalisableRange<float> (-24.0f, 24.0f, 1.0f), (float) defaultSemis[v], fmt (st)));
        l.add (std::make_unique<APF> (pid (vid (v, "level")), n + "Level", juce::NormalisableRange<float> (-60.0f, 6.0f, 0.1f, 2.5f), -3.0f, fmt (db)));
        l.add (std::make_unique<APF> (pid (vid (v, "pan")), n + "Pan", juce::NormalisableRange<float> (-100.0f, 100.0f, 1.0f), defaultPans[v],
                                      fmt ([] (float x) { const int i = juce::roundToInt (x); return i == 0 ? juce::String ("C") : (i < 0 ? "L" + juce::String (-i) : "R" + juce::String (i)); })));
        l.add (std::make_unique<APF> (pid (vid (v, "octave")), n + "Octave", juce::NormalisableRange<float> (-2.0f, 2.0f, 1.0f), 0.0f,
                                      fmt ([] (float x) { return signedStr (std::round (x), 0) + " oct"; })));
        l.add (std::make_unique<APF> (pid (vid (v, "detune")), n + "Detune", juce::NormalisableRange<float> (-50.0f, 50.0f, 1.0f), defaultDetune[v], fmt (cts)));
        l.add (std::make_unique<APF> (pid (vid (v, "formant")), n + "Formant", juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, fmt (st)));
        l.add (std::make_unique<APF> (pid (vid (v, "delay")), n + "Delay", juce::NormalisableRange<float> (0.0f, 80.0f, 1.0f), defaultDelays[v], fmt (ms)));
        l.add (std::make_unique<APF> (pid (vid (v, "flatten")), n + "Pitch Flatten", juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 0.0f, fmt (pct)));
        l.add (std::make_unique<APF> (pid (vid (v, "glide")), n + "Glide", juce::NormalisableRange<float> (0.0f, 500.0f, 1.0f, 0.5f), 30.0f, fmt (ms)));
    }

    // ---- choir & mix
    l.add (std::make_unique<APF> (pid ("choir"), "Choir Size", juce::NormalisableRange<float> (1.0f, 8.0f, 1.0f), 1.0f,
                                  fmt ([] (float v) { const int i = juce::roundToInt (v); return i == 1 ? juce::String ("Solo") : juce::String (i) + "x"; })));
    l.add (std::make_unique<APF> (pid ("spread"), "Ensemble Spread", juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 30.0f, fmt (pct)));
    l.add (std::make_unique<APF> (pid ("width"), "Stereo Width", juce::NormalisableRange<float> (0.0f, 200.0f, 1.0f), 100.0f, fmt (pct)));
    l.add (std::make_unique<APF> (pid ("revMix"), "Reverb Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 20.0f, fmt (pct)));
    l.add (std::make_unique<APF> (pid ("revSize"), "Reverb Size", juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 60.0f, fmt (pct)));
    l.add (std::make_unique<APF> (pid ("leadLevel"), "Lead Level", juce::NormalisableRange<float> (-60.0f, 6.0f, 0.1f, 2.5f), 0.0f, fmt (db)));
    l.add (std::make_unique<APF> (pid ("harmLevel"), "Harmony Level", juce::NormalisableRange<float> (-60.0f, 6.0f, 0.1f, 2.5f), 0.0f, fmt (db)));
    l.add (std::make_unique<APF> (pid ("output"), "Output Gain", juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f, fmt (db)));
    l.add (std::make_unique<APF> (pid ("seed"), "Humanize Seed", juce::NormalisableRange<float> (1.0f, 999.0f, 1.0f), 1.0f,
                                  fmt ([] (float v) { return "#" + juce::String (juce::roundToInt (v)); })));
    return l;
}

HarmonyForgeProcessor::HarmonyForgeProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "HarmonyForge", createLayout()),
      engine (std::make_unique<hf::HarmonyEngine>())
{
    auto p = [this] (const juce::String& id) { auto* r = apvts.getRawParameterValue (id); jassert (r != nullptr); return r; };
    pKey = p ("key"); pScale = p ("scale"); pRange = p ("range"); pTarget = p ("target"); pA4 = p ("a4");
    pRetune = p ("retune"); pAmount = p ("amount"); pHumanize = p ("humanize"); pFlex = p ("flex"); pNatVib = p ("natvib");
    pStability = p ("stability"); pSens = p ("sens"); pSib = p ("sib"); pTranspose = p ("transpose"); pLeadFormant = p ("leadFormant");
    pVibDepth = p ("vibDepth"); pVibRate = p ("vibRate"); pVibDelay = p ("vibDelay"); pLeadOn = p ("leadOn"); pFreeze = p ("freeze");
    pHarmMode = p ("harmMode"); pChoir = p ("choir"); pSpread = p ("spread"); pWidth = p ("width"); pRevMix = p ("revMix");
    pRevSize = p ("revSize"); pLeadLevel = p ("leadLevel"); pHarmLevel = p ("harmLevel"); pOutput = p ("output"); pSeed = p ("seed");
    for (int i = 0; i < 12; ++i) pNotes[(size_t) i] = p ("note" + juce::String (i));
    for (int v = 0; v < hf::kVoices; ++v)
        pVoice[(size_t) v] = { p (vid (v, "on")), p (vid (v, "interval")), p (vid (v, "semis")), p (vid (v, "level")), p (vid (v, "pan")),
                               p (vid (v, "octave")), p (vid (v, "detune")), p (vid (v, "formant")), p (vid (v, "delay")),
                               p (vid (v, "flatten")), p (vid (v, "glide")) };
    for (auto& a : uiVoiceMidi) a.store (-1.0f);
    engine->prepare (44100.0);
}

bool HarmonyForgeProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void HarmonyForgeProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    engine->setParams (readParams());
    engine->prepare (sampleRate);
    setLatencySamples (engine->getLatencySamples());
    reverb.setSampleRate (sampleRate);
    reverb.reset();
    revBuf.setSize (2, juce::jmax (1, samplesPerBlock));
    limGain = 1.0f;
    graphFifo.reset();
}

hf::Params HarmonyForgeProcessor::readParams()
{
    hf::Params p;
    p.key = (int) pKey->load(); p.scale = (int) pScale->load(); p.range = (int) pRange->load();
    p.targetMode = (int) pTarget->load(); p.harmonyMode = (int) pHarmMode->load();
    uint16_t mask = 0;
    for (int i = 0; i < 12; ++i) if (pNotes[(size_t) i]->load() > 0.5f) mask |= (uint16_t) (1u << i);
    p.customMask = mask;
    p.a4 = pA4->load();
    p.retuneMs = pRetune->load(); p.amount = pAmount->load() / 100.0f; p.humanize = pHumanize->load() / 100.0f;
    p.flexCents = pFlex->load(); p.naturalVibrato = pNatVib->load() / 100.0f; p.stabilityCents = pStability->load();
    p.sensitivity = pSens->load() / 100.0f; p.sibilance = pSib->load() / 100.0f;
    p.transpose = pTranspose->load(); p.leadFormantSt = pLeadFormant->load();
    p.vibDepthCents = pVibDepth->load(); p.vibRateHz = pVibRate->load(); p.vibDelayMs = pVibDelay->load();
    p.leadOn = pLeadOn->load() > 0.5f; p.freeze = pFreeze->load() > 0.5f;
    for (int v = 0; v < hf::kVoices; ++v)
    {
        const auto& s = pVoice[(size_t) v];
        auto& d = p.voice[v];
        d.on = s.on->load() > 0.5f; d.interval = (int) s.interval->load(); d.semis = (int) std::lround (s.semis->load());
        d.levelDb = s.level->load() <= -59.9f ? -200.0f : s.level->load();
        d.pan = s.pan->load() / 100.0f; d.octave = (int) std::lround (s.octave->load());
        d.detuneCents = s.detune->load(); d.formantSt = s.formant->load(); d.delayMs = s.delay->load();
        d.flatten = s.flatten->load() / 100.0f; d.glideMs = s.glide->load();
    }
    p.choirSize = (int) std::lround (pChoir->load()); p.spread = pSpread->load() / 100.0f;
    p.seed = (uint64_t) std::lround (pSeed->load());
    return p;
}

void HarmonyForgeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const auto t0 = juce::Time::getHighResolutionTicks();
    const int n = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    if (n == 0 || numOut == 0) return;
    if (revBuf.getNumSamples() < n) revBuf.setSize (2, n, false, false, true);

    engine->setParams (readParams());

    const float leadG = dbToGain (pLeadLevel->load()), harmG = dbToGain (pHarmLevel->load());
    const float outG = juce::Decibels::decibelsToGain (pOutput->load());
    const float width = pWidth->load() / 100.0f;

    juce::Reverb::Parameters rp;
    rp.roomSize = 0.3f + 0.69f * pRevSize->load() / 100.0f; rp.damping = 0.45f;
    rp.wetLevel = 0.7f * pRevMix->load() / 100.0f; rp.dryLevel = 0.0f; rp.width = 1.0f; rp.freezeMode = 0.0f;
    reverb.setParameters (rp);

    const float* inL = numIn > 0 ? buffer.getReadPointer (0) : nullptr;
    const float* inR = numIn > 1 ? buffer.getReadPointer (1) : inL;
    float* outL = buffer.getWritePointer (0);
    float* outR = numOut > 1 ? buffer.getWritePointer (1) : nullptr;
    float* rvL = revBuf.getWritePointer (0);
    float* rvR = revBuf.getWritePointer (1);

    auto it = midi.cbegin();
    const auto end = midi.cend();
    for (int i = 0; i < n; ++i)
    {
        while (it != end && (*it).samplePosition <= i)
        {
            const auto msg = (*it).getMessage();
            if (msg.isNoteOn()) engine->noteOn (msg.getNoteNumber());
            else if (msg.isNoteOff()) engine->noteOff (msg.getNoteNumber());
            else if (msg.isAllNotesOff() || msg.isAllSoundOff()) engine->allNotesOff();
            ++it;
        }
        const float x = inL == nullptr ? 0.0f : (inR != inL ? 0.5f * (inL[i] + inR[i]) : inL[i]);
        float dry, lead, hl, hr;
        engine->processSample (x, dry, lead, hl, hr);

        const float mid = 0.5f * (hl + hr), side = 0.5f * (hl - hr) * width;
        hl = (mid + side) * harmG; hr = (mid - side) * harmG;
        lead *= leadG;
        outL[i] = lead + hl;
        if (outR != nullptr) outR[i] = lead + hr;
        rvL[i] = hl + 0.25f * lead;
        rvR[i] = hr + 0.25f * lead;
    }
    while (it != end) { ++it; }

    reverb.processStereo (rvL, rvR, n);

    // output gain + linked instant-attack safety limiter (ceiling -0.3 dBFS)
    const float ceiling = 0.966f;
    const float rel = 1.0f - std::exp (-1.0f / (0.08f * (float) sr));
    float peak = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        float l = (outL[i] + rvL[i]) * outG;
        float r = outR != nullptr ? (outR[i] + rvR[i]) * outG : l;
        const float a = std::max (std::abs (l), std::abs (r));
        const float target = a > ceiling ? ceiling / a : 1.0f;
        if (target < limGain) limGain = target; else limGain += (target - limGain) * rel;
        l *= limGain; r *= limGain;
        outL[i] = l; if (outR != nullptr) outR[i] = r;
        peak = std::max (peak, std::max (std::abs (l), std::abs (r)));
    }
    for (int ch = 2; ch < numOut; ++ch) buffer.clear (ch, 0, n);

    // UI feed
    for (const auto& d : engine->display)
    {
        int s1, z1, s2, z2;
        graphFifo.prepareToWrite (1, s1, z1, s2, z2);
        if (z1 + z2 == 0) break;
        graphData[(size_t) (z1 > 0 ? s1 : s2)] = { d.detMidi, d.outMidi, d.note, d.voiced };
        graphFifo.finishedWrite (1);
    }
    engine->display.clear();
    uiDetMidi = engine->lastDetMidi; uiOutMidi = engine->lastOutMidi; uiCorrection = engine->lastCorrectionCents;
    uiConfidence = engine->lastConfidence; uiNote = engine->lastNote; uiVoiced = engine->lastVoiced;
    for (int v = 0; v < hf::kVoices; ++v) uiVoiceMidi[(size_t) v] = engine->lastVoiceMidi[(size_t) v];
    uiOutPeak = std::max (peak, uiOutPeak.load() * 0.9f);
    const double secs = juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - t0);
    uiCpu = (float) (100.0 * secs / (n / sr));
}

// ---------------------------------------------------------------- styles
juce::StringArray HarmonyForgeProcessor::styleNames()
{
    return { "Natural Tune (lead only)", "Hard Tune (robot)", "Pop / R&B Stack", "Gospel Choir", "Classical SATB",
             "Barbershop Quartet", "Cinematic Epic Choir", "Jazz Vocal Ensemble", "Indie Gang Vocals", "Soul / Motown Trio",
             "Doo-Wop Group", "Celtic Ethereal Choir", "Rock Anthem Stack", "Children's Choir" };
}

void HarmonyForgeProcessor::applyStyle (int s)
{
    auto set = [this] (const juce::String& id, float value)
    {
        if (auto* p = apvts.getParameter (id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (value));
            p->endChangeGesture();
        }
    };
    struct V { bool on; int interval; float level, pan; int oct; float detune, formant, delay, flatten, glide; };
    auto voices = [&] (std::initializer_list<V> vs)
    {
        int v = 0;
        for (const auto& x : vs)
        {
            set (vid (v, "on"), x.on ? 1.0f : 0.0f); set (vid (v, "interval"), (float) x.interval);
            set (vid (v, "level"), x.level); set (vid (v, "pan"), x.pan); set (vid (v, "octave"), (float) x.oct);
            set (vid (v, "detune"), x.detune); set (vid (v, "formant"), x.formant); set (vid (v, "delay"), x.delay);
            set (vid (v, "flatten"), x.flatten); set (vid (v, "glide"), x.glide);
            ++v;
        }
        for (; v < hf::kVoices; ++v) set (vid (v, "on"), 0.0f);
    };
    auto tune = [&] (float retune, float humanize, float natvib, float vibDepth, float stability)
    {
        set ("retune", retune); set ("amount", 100.0f); set ("humanize", humanize); set ("natvib", natvib);
        set ("vibDepth", vibDepth); set ("stability", stability); set ("flex", 0.0f); set ("leadOn", 1.0f);
        set ("transpose", 0.0f); set ("leadFormant", 0.0f); set ("harmMode", 0.0f); set ("freeze", 0.0f);
    };
    auto mix = [&] (float choir, float spread, float width, float rev, float size, float harmLevel)
    {
        set ("choir", choir); set ("spread", spread); set ("width", width); set ("revMix", rev); set ("revSize", size);
        set ("harmLevel", harmLevel); set ("leadLevel", 0.0f);
    };
    // interval indices: 0 -2Oct, 1 -Oct, 2 -7th, 3 -6th, 4 -5th, 5 -4th, 6 -3rd, 7 -2nd, 8 Uni, 9 +2nd, 10 +3rd, 11 +4th, 12 +5th, 13 +6th, 14 +7th, 15 +Oct, 16 +2Oct
    switch (s)
    {
        case 0: tune (45, 50, 100, 0, 15); voices ({}); mix (1, 20, 100, 12, 45, 0); break;
        case 1: tune (0, 0, 0, 0, 5);  voices ({}); mix (1, 0, 100, 10, 40, 0); break;
        case 2: tune (15, 20, 100, 0, 15);
                voices ({ { true, 10, -4, -45, 0, -3, 0, 0, 0, 25 }, { true, 12, -5, 45, 0, 3, 0, 6, 0, 25 },
                          { true, 8, -9, -85, 0, -9, 0.4f, 11, 20, 25 }, { true, 8, -9, 85, 0, 9, -0.4f, 17, 20, 25 } });
                mix (2, 15, 140, 15, 40, 0); break;
        case 3: tune (25, 40, 120, 20, 15);
                voices ({ { true, 10, -3, -40, 0, -4, 0, 4, 0, 40 }, { true, 12, -4, 40, 0, 4, 0, 10, 0, 40 },
                          { true, 6, -4, -70, 0, -6, -0.5f, 14, 0, 40 }, { true, 1, -7, 60, 0, 5, -1.0f, 8, 30, 40 } });
                mix (6, 55, 130, 30, 70, 0); break;
        case 4: tune (30, 30, 100, 15, 15);
                voices ({ { true, 6, -3, -30, 0, -3, -0.5f, 6, 30, 60 }, { true, 4, -3, 30, 0, 3, -1.5f, 10, 30, 60 },
                          { true, 1, -4, -60, 0, -5, -2.0f, 12, 30, 60 }, { true, 1, -5, 60, -1, 5, -3.0f, 16, 40, 60 } });
                mix (8, 35, 150, 45, 85, 0); break;
        case 5: tune (10, 0, 0, 0, 10);
                voices ({ { true, 10, -4, -35, 0, 0, 0.5f, 0, 60, 15 }, { true, 6, -4, 35, 0, 0, -0.5f, 0, 60, 15 },
                          { true, 1, -3, 0, 0, 0, -1.5f, 0, 60, 15 } });
                mix (1, 5, 100, 15, 35, 0); break;
        case 6: tune (40, 30, 80, 10, 20);
                voices ({ { true, 12, -4, -50, 0, -5, 0, 10, 20, 120 }, { true, 1, -3, 30, 0, 5, -2.0f, 15, 20, 120 },
                          { true, 15, -7, -80, 0, -8, 1.0f, 20, 20, 120 }, { true, 1, -5, 80, -1, 8, -3.0f, 25, 30, 120 } });
                mix (8, 70, 180, 55, 95, 0); break;
        case 7: tune (20, 20, 90, 0, 15);
                voices ({ { true, 10, -4, -30, 0, -3, 0, 4, 10, 40 }, { true, 12, -4, 30, 0, 3, 0, 7, 10, 40 },
                          { true, 14, -6, -60, 0, -5, 0.3f, 10, 10, 40 }, { true, 6, -5, 60, 0, 5, -0.5f, 13, 10, 40 } });
                mix (1, 20, 120, 20, 50, 0); break;
        case 8: tune (80, 60, 100, 0, 20);
                voices ({ { true, 8, -5, -60, 0, -12, 0.5f, 18, 0, 20 }, { true, 1, -5, 50, 0, 10, -1.0f, 26, 0, 20 },
                          { true, 10, -7, -30, 0, -6, 0, 32, 0, 20 }, { true, 8, -6, 80, 0, 14, -0.6f, 40, 0, 20 } });
                mix (5, 90, 160, 25, 50, 0); break;
        case 9: tune (20, 20, 100, 0, 15);
                voices ({ { true, 10, -3, -50, 0, -4, 1.0f, 5, 10, 30 }, { true, 12, -4, 50, 0, 4, 1.0f, 9, 10, 30 } });
                mix (2, 25, 120, 25, 55, 0); break;
        case 10: tune (20, 10, 60, 0, 15);
                voices ({ { true, 10, -4, -40, 0, -3, 0, 4, 20, 30 }, { true, 12, -4, 40, 0, 3, 0, 6, 20, 30 },
                          { true, 1, -3, 0, -1, 0, -2.5f, 2, 40, 30 }, { true, 15, -8, 20, 0, 0, 2.0f, 8, 20, 30 } });
                mix (1, 15, 90, 20, 30, 0); break;
        case 11: tune (50, 40, 100, 10, 20);
                voices ({ { true, 12, -5, -55, 0, -4, 1.5f, 15, 20, 200 }, { true, 15, -8, 55, 0, 4, 2.0f, 25, 20, 200 },
                          { true, 8, -8, -85, 0, -9, 1.5f, 35, 20, 200 } });
                mix (6, 50, 170, 70, 95, 0); break;
        case 12: tune (15, 10, 100, 0, 15);
                voices ({ { true, 12, -3, -50, 0, -5, 0, 5, 0, 20 }, { true, 1, -4, 40, 0, 5, -1.0f, 9, 0, 20 },
                          { true, 15, -8, -75, 0, -7, 0.8f, 12, 0, 20 }, { true, 5, -6, 75, 0, 7, 0, 15, 0, 20 } });
                mix (4, 60, 150, 30, 60, 0); break;
        case 13: tune (30, 30, 100, 0, 15);
                voices ({ { true, 10, -3, -45, 0, -5, 3.0f, 8, 0, 40 }, { true, 8, -4, 45, 0, 6, 3.0f, 14, 0, 40 } });
                mix (8, 45, 140, 40, 70, 0); break;
        default: break;
    }
}

// ---------------------------------------------------------------- state
void HarmonyForgeProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void HarmonyForgeProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* HarmonyForgeProcessor::createEditor() { return new HarmonyForgeEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HarmonyForgeProcessor(); }
