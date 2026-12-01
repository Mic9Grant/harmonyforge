// © 2026 Danvion Michael Grant — all rights reserved
// Harmony Forge — editor (UI).
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace hfui
{
const juce::Colour cyan { 0xff1fe6f5 }, pink { 0xffff3d8e }, amber { 0xffffc23d }, green { 0xff6dff9e };
const juce::Colour track { 0xff16252e }, dropdown { 0xe0141c22 };

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
};

class PitchGraph : public juce::Component
{
public:
    explicit PitchGraph (HarmonyForgeProcessor& p) : proc (p) {}
    void push (const HarmonyForgeProcessor::GraphPoint& pt);
    void paint (juce::Graphics&) override;
private:
    HarmonyForgeProcessor& proc;
    static constexpr int kHist = 1024;
    std::array<HarmonyForgeProcessor::GraphPoint, kHist> hist {};
    int write = 0, count = 0;
    float centre = 60.0f;
};

class AboutOverlay : public juce::Component
{
public:
    AboutOverlay();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override { setVisible (false); }
private:
    juce::TextButton close { "CLOSE" };
    juce::Rectangle<int> card() const;
};
} // namespace hfui

class HarmonyForgeEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HarmonyForgeEditor (HarmonyForgeProcessor&);
    ~HarmonyForgeEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void refreshForTest() { timerCallback(); }
    void showAbout (bool show) { about.setVisible (show); }

private:
    void timerCallback() override;

    struct Knob
    {
        juce::Slider slider;
        juce::Label name;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
        bool small = false;
    };
    Knob& addKnob (const juce::String& paramId, const juce::String& label, juce::Colour colour, bool small, bool bipolar = false);
    void placeKnob (Knob& k, int x, int y, int w);
    juce::ComboBox& addCombo (juce::ComboBox& box, const juce::String& paramId);

    HarmonyForgeProcessor& proc;
    hfui::LookAndFeel lnf;
    juce::DropShadowEffect shadow;
    juce::Image background;

    using ComboAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::vector<std::unique_ptr<ComboAtt>> comboAtts;
    std::vector<std::unique_ptr<ButtonAtt>> buttonAtts;
    std::vector<std::unique_ptr<Knob>> knobs;

    juce::ComboBox keyBox, scaleBox, rangeBox, targetBox, modeBox, styleBox;
    std::array<juce::TextButton, 12> noteButtons;
    juce::TextButton leadOnButton { "AUTO-TUNE ON" }, freezeButton { "FREEZE HARM." }, aboutButton { "ABOUT" };

    struct VoiceUI
    {
        juce::TextButton on;
        juce::ComboBox interval;
        juce::Slider semis;
        juce::Label midiInfo;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> semisAtt;
        std::array<Knob*, 8> knobs {};
    };
    std::array<VoiceUI, hf::kVoices> voices;

    // named knob pointers for layout
    std::array<Knob*, 8> tuneRow1 {};
    std::array<Knob*, 6> tuneRow2 {};
    std::array<Knob*, 9> choirKnobs {};

    hfui::PitchGraph graph;
    hfui::AboutOverlay about;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HarmonyForgeEditor)
};
