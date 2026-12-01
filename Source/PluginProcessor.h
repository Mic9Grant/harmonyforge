// © 2026 Danvion Michael Grant — all rights reserved
// Harmony Forge — audio processor.
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <atomic>
#include <memory>
#include "HarmonyEngine.h"

class HarmonyForgeProcessor : public juce::AudioProcessor
{
public:
    HarmonyForgeProcessor();
    ~HarmonyForgeProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static juce::StringArray styleNames();
    void applyStyle (int styleIndex);

    juce::AudioProcessorValueTreeState apvts;

    // ---- UI feed (lock-free)
    struct GraphPoint { float det, out; int note; bool voiced; };
    static constexpr int kFifoSize = 2048;
    juce::AbstractFifo graphFifo { kFifoSize };
    std::array<GraphPoint, kFifoSize> graphData {};

    std::atomic<float> uiDetMidi { 0 }, uiOutMidi { 0 }, uiCorrection { 0 }, uiConfidence { 0 };
    std::atomic<int> uiNote { -1 };
    std::atomic<bool> uiVoiced { false };
    std::array<std::atomic<float>, hf::kVoices> uiVoiceMidi {};
    std::atomic<float> uiOutPeak { 0 }, uiCpu { 0 };

    const hf::HarmonyEngine& getEngine() const { return *engine; }
    static juce::String noteName (int midi);

private:
    hf::Params readParams();

    std::unique_ptr<hf::HarmonyEngine> engine;
    juce::Reverb reverb;
    juce::AudioBuffer<float> revBuf;
    float limGain = 1.0f;
    double sr = 44100.0;

    // raw parameter pointers (audio thread reads atomics only)
    struct VoicePtrs { std::atomic<float> *on, *interval, *semis, *level, *pan, *octave, *detune, *formant, *delay, *flatten, *glide; };
    std::atomic<float> *pKey, *pScale, *pRange, *pTarget, *pA4, *pRetune, *pAmount, *pHumanize, *pFlex, *pNatVib,
                       *pStability, *pSens, *pSib, *pTranspose, *pLeadFormant, *pVibDepth, *pVibRate, *pVibDelay,
                       *pLeadOn, *pFreeze, *pHarmMode, *pChoir, *pSpread, *pWidth, *pRevMix, *pRevSize,
                       *pLeadLevel, *pHarmLevel, *pOutput, *pSeed;
    std::array<std::atomic<float>*, 12> pNotes {};
    std::array<VoicePtrs, hf::kVoices> pVoice {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HarmonyForgeProcessor)
};
