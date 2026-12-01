// © 2026 Danvion Michael Grant — all rights reserved
// Harmony Forge — editor (UI).
#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
constexpr int kW = 1200, kH = 712;
const juce::Colour laneColours[hf::kVoices] = { hfui::cyan, hfui::pink, hfui::amber, hfui::green };

juce::Font bold (float h) { return juce::Font (juce::FontOptions (h, juce::Font::bold)); }

void shadowText (juce::Graphics& g, const juce::String& t, juce::Rectangle<int> r, float size, juce::Colour c,
                 juce::Justification j = juce::Justification::centredLeft)
{
    g.setFont (bold (size));
    g.setColour (juce::Colours::black.withAlpha (0.75f));
    g.drawText (t, r.translated (1, 2), j, false);
    g.setColour (c);
    g.drawText (t, r, j, false);
}
} // namespace

// ================================================================ LookAndFeel
namespace hfui
{
LookAndFeel::LookAndFeel()
{
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::rotarySliderOutlineColourId, track);
    setColour (juce::Label::textColourId, juce::Colours::white);
    setColour (juce::ComboBox::backgroundColourId, dropdown);
    setColour (juce::ComboBox::outlineColourId, cyan.withAlpha (0.45f));
    setColour (juce::ComboBox::textColourId, juce::Colours::white);
    setColour (juce::ComboBox::arrowColourId, cyan);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xf5141c22));
    setColour (juce::PopupMenu::textColourId, juce::Colours::white);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, cyan);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colour (0xff0a1016));
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xa0141c22));
    setColour (juce::TextButton::buttonOnColourId, pink);
    setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::ComboBox::focusedOutlineColourId, cyan);
}

juce::Font LookAndFeel::getLabelFont (juce::Label& l) { return bold (l.getFont().getHeight()); }
juce::Font LookAndFeel::getComboBoxFont (juce::ComboBox& b) { return bold (juce::jmin (15.0f, b.getHeight() * 0.62f)); }
juce::Font LookAndFeel::getPopupMenuFont() { return bold (15.0f); }
juce::Font LookAndFeel::getTextButtonFont (juce::TextButton&, int h) { return bold (juce::jmin (15.0f, h * 0.6f)); }

juce::Label* LookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (bold (s.getProperties().getWithDefault ("small", false) ? 12.0f : 14.0f));
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::textColourId, juce::Colours::white);
    return l;
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s)
{
    const auto b = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3.0f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float thick = juce::jmax (3.0f, r * 0.17f);
    const float arcR = r - thick * 0.5f;
    const float angle = start + pos * (end - start);
    const auto fill = s.findColour (juce::Slider::rotarySliderFillColourId);

    g.setColour (juce::Colour (0x900a1016));
    g.fillEllipse (c.x - r * 0.72f, c.y - r * 0.72f, r * 1.44f, r * 1.44f);

    juce::Path bgArc; bgArc.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, start, end, true);
    g.setColour (track);
    g.strokePath (bgArc, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const bool bipolar = s.getProperties().getWithDefault ("bipolar", false);
    const float from = bipolar ? (start + end) * 0.5f : start;
    if (std::abs (angle - from) > 0.001f)
    {
        juce::Path v; v.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, juce::jmin (from, angle), juce::jmax (from, angle), true);
        g.setColour (fill);
        g.strokePath (v, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    const juce::Point<float> tip (c.x + (r * 0.55f) * std::sin (angle), c.y - (r * 0.55f) * std::cos (angle));
    g.setColour (juce::Colours::white);
    g.drawLine ({ c, tip }, juce::jmax (2.0f, r * 0.08f));
    g.fillEllipse (juce::Rectangle<float> (thick * 0.9f, thick * 0.9f).withCentre (tip));
}

// ================================================================ Pitch graph
void PitchGraph::push (const HarmonyForgeProcessor::GraphPoint& pt)
{
    hist[(size_t) write] = pt;
    write = (write + 1) % kHist;
    count = juce::jmin (count + 1, kHist);
}

void PitchGraph::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0x880a1016));
    g.fillRoundedRectangle (b, 8.0f);
    g.setColour (cyan.withAlpha (0.35f));
    g.drawRoundedRectangle (b.reduced (0.5f), 8.0f, 1.0f);

    // follow the singer: centre on recent voiced output
    float sum = 0; int nv = 0;
    for (int i = 0; i < juce::jmin (count, 200); ++i)
    {
        const auto& p = hist[(size_t) ((write - 1 - i + kHist) % kHist)];
        if (p.voiced) { sum += p.out; ++nv; }
    }
    if (nv > 0) centre += (sum / nv - centre) * 0.15f;
    const float span = 18.0f, lo = centre - span * 0.5f;
    const auto area = b.reduced (6.0f, 8.0f).withTrimmedLeft (34.0f);
    auto yOf = [&] (float m) { return area.getBottom() - (m - lo) / span * area.getHeight(); };

    const int key = (int) proc.apvts.getRawParameterValue ("key")->load();
    const int scale = (int) proc.apvts.getRawParameterValue ("scale")->load();
    uint16_t custom = 0;
    for (int i = 0; i < 12; ++i)
        if (proc.apvts.getRawParameterValue ("note" + juce::String (i))->load() > 0.5f) custom |= (uint16_t) (1u << i);
    const uint16_t mask = hf::absoluteScaleMask (scale, key, custom);

    for (int m = (int) std::floor (lo); m <= (int) std::ceil (lo + span); ++m)
    {
        const float y = yOf ((float) m);
        if (y < area.getY() - 1 || y > area.getBottom() + 1) continue;
        const bool in = hf::inMask (m, mask);
        g.setColour (juce::Colours::white.withAlpha (in ? (m % 12 == key ? 0.30f : 0.16f) : 0.05f));
        g.drawHorizontalLine ((int) y, area.getX(), area.getRight());
        if (in)
        {
            g.setFont (bold (11.0f));
            g.setColour (m % 12 == key ? cyan : juce::Colours::white.withAlpha (0.7f));
            g.drawText (HarmonyForgeProcessor::noteName (m), juce::Rectangle<float> (b.getX() + 4, y - 7, 32, 14), juce::Justification::centredLeft);
        }
    }

    const float dx = area.getWidth() / 400.0f;
    auto drawLine = [&] (bool corrected, juce::Colour col, float w)
    {
        juce::Path p; bool started = false;
        for (int i = 0; i < juce::jmin (count, 400); ++i)
        {
            const auto& pt = hist[(size_t) ((write - 1 - i + kHist) % kHist)];
            const float x = area.getRight() - i * dx;
            if (! pt.voiced) { started = false; continue; }
            const float y = juce::jlimit (area.getY(), area.getBottom(), yOf (corrected ? pt.out : pt.det));
            if (! started) { p.startNewSubPath (x, y); started = true; } else p.lineTo (x, y);
        }
        g.setColour (col);
        g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };
    drawLine (false, pink.withAlpha (0.9f), 1.6f);
    drawLine (true, cyan, 2.6f);

    g.setFont (bold (12.0f));
    g.setColour (pink); g.drawText ("INPUT", juce::Rectangle<float> (area.getRight() - 140, b.getY() + 6, 60, 14), juce::Justification::centredRight);
    g.setColour (cyan); g.drawText ("TUNED", juce::Rectangle<float> (area.getRight() - 70, b.getY() + 6, 64, 14), juce::Justification::centredRight);
}

// ================================================================ About
AboutOverlay::AboutOverlay()
{
    addAndMakeVisible (close);
    close.setColour (juce::TextButton::buttonColourId, pink);
    close.onClick = [this] { setVisible (false); };
}

juce::Rectangle<int> AboutOverlay::card() const { return getLocalBounds().withSizeKeepingCentre (700, 500); }

void AboutOverlay::resized() { close.setBounds (card().removeFromBottom (56).withSizeKeepingCentre (120, 32)); }

void AboutOverlay::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xd0050809));
    const auto c = card();
    g.setColour (juce::Colour (0xf0101820));
    g.fillRoundedRectangle (c.toFloat(), 14.0f);
    g.setColour (cyan.withAlpha (0.7f));
    g.drawRoundedRectangle (c.toFloat().reduced (1.0f), 14.0f, 2.0f);

    auto r = c.reduced (36, 26);
    shadowText (g, "HARMONY FORGE", r.removeFromTop (40), 34.0f, cyan);
    shadowText (g, "Vocal Harmonizer  |  Auto-Tune  |  Choir Engine", r.removeFromTop (22), 16.0f, pink);
    shadowText (g, "Version 1.0.0   -   VST3 / AU / Standalone   -   Audio effect with MIDI input", r.removeFromTop (22), 13.0f, juce::Colours::white.withAlpha (0.8f));
    r.removeFromTop (12);

    const juce::String body =
        "Harmony Forge listens to a lead vocal, tracks its pitch in real time (YIN detector with octave-error "
        "suppression), corrects it to your key and scale, and builds up to four harmony voices from it. "
        "Each harmony voice can follow the scale (diatonic 3rds, 5ths...), a fixed semitone shift, or the "
        "chord you play on a MIDI keyboard, and can be multiplied into a choir of up to 32 virtual singers "
        "with their own seeded timing, pitch drift and formant fingerprint.\n\n"
        "Pitch shifting uses pitch-synchronous overlap-add (PSOLA), so formants stay natural; each voice also "
        "has its own formant shift. Consonants and breaths bypass the shifter automatically.\n\n"
        "The design spec has 300 features (250 harmonizer + 50 auto-tune). Version 1.0 implements 73 of them fully "
        "and 42 in part; FEATURES.md lists every feature with its status.";
    g.setFont (bold (14.0f));
    g.setColour (juce::Colours::white.withAlpha (0.92f));
    g.drawFittedText (body, r.removeFromTop (220), juce::Justification::topLeft, 14, 1.0f);

    r.removeFromTop (4);
    shadowText (g, "Designed by Danvion Michael Grant", r.removeFromTop (22), 15.0f, juce::Colours::white);
    shadowText (g, "Built with JUCE 8. VST is a trademark of Steinberg Media Technologies GmbH.", r.removeFromTop (20), 12.0f, juce::Colours::white.withAlpha (0.7f));
    shadowText (g, juce::String::fromUTF8 ("\xc2\xa9 2026 Danvion Michael Grant \xe2\x80\x94 all rights reserved"), r.removeFromTop (22), 14.0f, cyan);
}
} // namespace hfui

// ================================================================ Editor
HarmonyForgeEditor::HarmonyForgeEditor (HarmonyForgeProcessor& p)
    : AudioProcessorEditor (&p), proc (p), graph (p)
{
    setLookAndFeel (&lnf);
    shadow.setShadowProperties (juce::DropShadow (juce::Colours::black, 6, { 1, 2 }));
    background = juce::ImageCache::getFromMemory (BinaryData::background_jpg, BinaryData::background_jpgSize);

    // ---- header
    addAndMakeVisible (styleBox);
    styleBox.setTextWhenNothingSelected ("Load a style...");
    styleBox.addItemList (HarmonyForgeProcessor::styleNames(), 1);
    styleBox.onChange = [this]
    {
        const int id = styleBox.getSelectedId();
        if (id > 0) proc.applyStyle (id - 1);
    };
    addAndMakeVisible (aboutButton);
    aboutButton.setColour (juce::TextButton::buttonColourId, hfui::pink);
    aboutButton.onClick = [this] { about.setVisible (true); about.toFront (false); };

    // ---- pitch & auto-tune
    addCombo (keyBox, "key");
    addCombo (scaleBox, "scale");
    addCombo (rangeBox, "range");
    addCombo (targetBox, "target");
    const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    for (int i = 0; i < 12; ++i)
    {
        auto& b = noteButtons[(size_t) i];
        b.setButtonText (names[i]);
        b.setClickingTogglesState (true);
        b.setColour (juce::TextButton::buttonOnColourId, hfui::cyan.withAlpha (0.85f));
        b.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff0a1016));
        b.setTooltip ("Custom scale note (used when Scale = Custom)");
        addAndMakeVisible (b);
        buttonAtts.push_back (std::make_unique<ButtonAtt> (proc.apvts, "note" + juce::String (i), b));
    }
    for (auto* b : { &leadOnButton, &freezeButton })
    {
        b->setClickingTogglesState (true);
        addAndMakeVisible (*b);
    }
    leadOnButton.setColour (juce::TextButton::buttonOnColourId, hfui::cyan.withAlpha (0.85f));
    leadOnButton.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff0a1016));
    buttonAtts.push_back (std::make_unique<ButtonAtt> (proc.apvts, "leadOn", leadOnButton));
    buttonAtts.push_back (std::make_unique<ButtonAtt> (proc.apvts, "freeze", freezeButton));

    tuneRow1 = { &addKnob ("retune", "RETUNE", hfui::cyan, false), &addKnob ("amount", "AMOUNT", hfui::cyan, false),
                 &addKnob ("humanize", "HUMANIZE", hfui::cyan, false), &addKnob ("flex", "FLEX-TUNE", hfui::cyan, false),
                 &addKnob ("natvib", "NAT. VIB", hfui::cyan, false), &addKnob ("stability", "STABILITY", hfui::cyan, false),
                 &addKnob ("sens", "TRACKING", hfui::cyan, false), &addKnob ("sib", "SIBILANCE", hfui::cyan, false) };
    tuneRow2 = { &addKnob ("transpose", "TRANSPOSE", hfui::pink, false, true), &addKnob ("leadFormant", "FORMANT", hfui::pink, false, true),
                 &addKnob ("vibDepth", "VIB DEPTH", hfui::pink, false), &addKnob ("vibRate", "VIB RATE", hfui::pink, false),
                 &addKnob ("vibDelay", "VIB DELAY", hfui::pink, false), &addKnob ("a4", "A4 REF", hfui::pink, false, true) };

    addAndMakeVisible (graph);

    // ---- voices
    addCombo (modeBox, "harmMode");
    for (int v = 0; v < hf::kVoices; ++v)
    {
        auto& vu = voices[(size_t) v];
        const auto col = laneColours[v];
        const juce::String pre = "v" + juce::String (v + 1);
        vu.on.setButtonText ("VOICE " + juce::String (v + 1));
        vu.on.setClickingTogglesState (true);
        vu.on.setColour (juce::TextButton::buttonOnColourId, col.withAlpha (0.9f));
        vu.on.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff0a1016));
        addAndMakeVisible (vu.on);
        buttonAtts.push_back (std::make_unique<ButtonAtt> (proc.apvts, pre + "on", vu.on));

        addCombo (vu.interval, pre + "interval");
        vu.interval.setColour (juce::ComboBox::outlineColourId, col.withAlpha (0.6f));
        vu.interval.setColour (juce::ComboBox::arrowColourId, col);

        vu.semis.setSliderStyle (juce::Slider::LinearHorizontal);
        vu.semis.setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 22);
        vu.semis.setColour (juce::Slider::trackColourId, col);
        vu.semis.setColour (juce::Slider::backgroundColourId, hfui::track);
        vu.semis.setColour (juce::Slider::thumbColourId, juce::Colours::white);
        vu.semis.setComponentEffect (&shadow);
        addAndMakeVisible (vu.semis);
        vu.semisAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, pre + "semis", vu.semis);

        vu.midiInfo.setText ("MIDI chord note " + juce::String (v + 1) + " (highest first)", juce::dontSendNotification);
        vu.midiInfo.setFont (bold (12.0f));
        vu.midiInfo.setJustificationType (juce::Justification::centredLeft);
        vu.midiInfo.setComponentEffect (&shadow);
        addAndMakeVisible (vu.midiInfo);

        vu.knobs = { &addKnob (pre + "level", "LEVEL", col, true), &addKnob (pre + "pan", "PAN", col, true, true),
                     &addKnob (pre + "octave", "OCTAVE", col, true, true), &addKnob (pre + "detune", "DETUNE", col, true, true),
                     &addKnob (pre + "formant", "FORMANT", col, true, true), &addKnob (pre + "delay", "DELAY", col, true),
                     &addKnob (pre + "flatten", "FLATTEN", col, true), &addKnob (pre + "glide", "GLIDE", col, true) };
    }

    // ---- choir & mix
    choirKnobs = { &addKnob ("choir", "CHOIR SIZE", hfui::cyan, false), &addKnob ("spread", "SPREAD", hfui::cyan, false),
                   &addKnob ("width", "WIDTH", hfui::cyan, false), &addKnob ("seed", "SEED", hfui::cyan, false),
                   &addKnob ("revMix", "REVERB", hfui::pink, false), &addKnob ("revSize", "ROOM", hfui::pink, false),
                   &addKnob ("leadLevel", "LEAD", hfui::pink, false), &addKnob ("harmLevel", "HARMONY", hfui::pink, false),
                   &addKnob ("output", "OUTPUT", hfui::pink, false, true) };

    addChildComponent (about);

    setSize (kW, kH);
    timerCallback();
    startTimerHz (30);
}

HarmonyForgeEditor::~HarmonyForgeEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

HarmonyForgeEditor::Knob& HarmonyForgeEditor::addKnob (const juce::String& id, const juce::String& label, juce::Colour colour, bool small, bool bipolar)
{
    auto k = std::make_unique<Knob>();
    k->small = small;
    k->slider.getProperties().set ("small", small);
    k->slider.getProperties().set ("bipolar", bipolar);
    k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, small ? 50 : 76, small ? 14 : 16);
    k->slider.setColour (juce::Slider::rotarySliderFillColourId, colour);
    k->slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k->slider.setComponentEffect (&shadow);
    k->slider.setPopupDisplayEnabled (false, false, nullptr);
    addAndMakeVisible (k->slider);
    k->att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k->slider);
    if (auto* prm = proc.apvts.getParameter (id)) k->slider.setTooltip (prm->getName (64));

    k->name.setText (label, juce::dontSendNotification);
    k->name.setFont (bold (small ? 11.0f : 13.0f));
    k->name.setJustificationType (juce::Justification::centred);
    k->name.setComponentEffect (&shadow);
    k->name.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (k->name);
    knobs.push_back (std::move (k));
    return *knobs.back();
}

void HarmonyForgeEditor::placeKnob (Knob& k, int x, int y, int w)
{
    const int nameH = k.small ? 13 : 16;
    const int h = k.small ? 64 : 76;
    k.name.setBounds (x - 4, y, w + 8, nameH);
    k.slider.setBounds (x, y + nameH, w, h);
}

juce::ComboBox& HarmonyForgeEditor::addCombo (juce::ComboBox& box, const juce::String& id)
{
    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id)))
        box.addItemList (c->choices, 1);
    addAndMakeVisible (box);
    comboAtts.push_back (std::make_unique<ComboAtt> (proc.apvts, id, box));
    return box;
}

void HarmonyForgeEditor::resized()
{
    styleBox.setBounds (780, 16, 230, 28);
    aboutButton.setBounds (1090, 16, 86, 28);

    keyBox.setBounds (24, 98, 70, 26);
    scaleBox.setBounds (102, 98, 176, 26);
    rangeBox.setBounds (286, 98, 140, 26);
    targetBox.setBounds (434, 98, 150, 26);
    for (int i = 0; i < 12; ++i) noteButtons[(size_t) i].setBounds (24 + i * 47, 140, 43, 24);

    for (int i = 0; i < 8; ++i) placeKnob (*tuneRow1[(size_t) i], 24 + i * 70, 176, 66);
    for (int i = 0; i < 6; ++i) placeKnob (*tuneRow2[(size_t) i], 24 + i * 70, 272, 66);
    leadOnButton.setBounds (452, 292, 132, 28);
    freezeButton.setBounds (452, 328, 132, 28);

    graph.setBounds (610, 84, 566, 212);

    modeBox.setBounds (210, 374, 200, 26);
    for (int v = 0; v < hf::kVoices; ++v)
    {
        auto& vu = voices[(size_t) v];
        const int x0 = 24 + v * 196;
        vu.on.setBounds (x0, 410, 100, 26);
        vu.interval.setBounds (x0, 442, 188, 26);
        vu.semis.setBounds (x0, 442, 188, 26);
        vu.midiInfo.setBounds (x0, 442, 188, 26);
        for (int k = 0; k < 8; ++k)
            placeKnob (*vu.knobs[(size_t) k], x0 + (k % 4) * 47, 476 + (k / 4) * 82, 45);
    }

    for (int i = 0; i < 9; ++i) placeKnob (*choirKnobs[(size_t) i], 822 + (i % 4) * 89, 404 + (i / 4) * 99, 82);

    about.setBounds (getLocalBounds());
}

void HarmonyForgeEditor::paint (juce::Graphics& g)
{
    if (background.isValid())
        g.drawImage (background, getLocalBounds().toFloat(), juce::RectanglePlacement::fillDestination);
    else
        g.fillAll (juce::Colour (0xff0a1016));

    // header
    shadowText (g, "HARMONY FORGE", { 24, 8, 420, 38 }, 32.0f, juce::Colours::white);
    shadowText (g, "VOCAL HARMONIZER  |  AUTO-TUNE  |  CHOIR ENGINE", { 26, 44, 520, 16 }, 12.0f, hfui::cyan);
    shadowText (g, "STYLE", { 720, 16, 54, 28 }, 14.0f, juce::Colours::white, juce::Justification::centredRight);

    // section headings
    shadowText (g, "PITCH & AUTO-TUNE", { 24, 64, 300, 18 }, 15.0f, hfui::cyan);
    shadowText (g, "LIVE PITCH", { 610, 64, 300, 18 }, 15.0f, hfui::cyan);
    shadowText (g, "HARMONY VOICES", { 24, 376, 180, 22 }, 15.0f, hfui::cyan);
    shadowText (g, "CHOIR & MIX", { 822, 376, 300, 22 }, 15.0f, hfui::cyan);

    const auto small = juce::Colours::white.withAlpha (0.85f);
    shadowText (g, "KEY", { 24, 82, 70, 14 }, 11.0f, small);
    shadowText (g, "SCALE", { 102, 82, 120, 14 }, 11.0f, small);
    shadowText (g, "INPUT RANGE", { 286, 82, 140, 14 }, 11.0f, small);
    shadowText (g, "TARGET", { 434, 82, 140, 14 }, 11.0f, small);

    // active scale notes shown as dots above the note grid
    {
        const int key = (int) proc.apvts.getRawParameterValue ("key")->load();
        const int scale = (int) proc.apvts.getRawParameterValue ("scale")->load();
        uint16_t custom = 0;
        for (int i = 0; i < 12; ++i)
            if (proc.apvts.getRawParameterValue ("note" + juce::String (i))->load() > 0.5f) custom |= (uint16_t) (1u << i);
        const uint16_t mask = hf::absoluteScaleMask (scale, key, custom);
        for (int i = 0; i < 12; ++i)
        {
            const float cx = 24.0f + i * 47 + 21.5f;
            g.setColour (hf::inMask (i, mask) ? (i == key ? hfui::cyan : hfui::pink) : juce::Colours::white.withAlpha (0.15f));
            g.fillEllipse (cx - 3.0f, 131.0f, 6.0f, 6.0f);
        }
    }

    // tuner / readout under the graph
    {
        const bool voiced = proc.uiVoiced.load();
        const int note = proc.uiNote.load();
        const float det = proc.uiDetMidi.load();
        shadowText (g, voiced ? HarmonyForgeProcessor::noteName (note) : juce::String ("--"), { 610, 304, 110, 44 }, 36.0f,
                    voiced ? hfui::cyan : juce::Colours::white.withAlpha (0.5f));

        const auto bar = juce::Rectangle<float> (730, 312, 300, 12);
        g.setColour (hfui::track); g.fillRoundedRectangle (bar, 6.0f);
        g.setColour (juce::Colours::white.withAlpha (0.6f)); g.fillRect (bar.getCentreX() - 1, bar.getY() - 3, 2.0f, bar.getHeight() + 6);
        if (voiced && note >= 0)
        {
            const float cents = juce::jlimit (-50.0f, 50.0f, (det - (float) note) * 100.0f);
            const float x = bar.getCentreX() + cents / 50.0f * bar.getWidth() * 0.5f;
            g.setColour (std::abs (cents) < 10 ? hfui::green : hfui::pink);
            g.fillEllipse (x - 8, bar.getCentreY() - 8, 16, 16);
            shadowText (g, juce::String (cents >= 0 ? "+" : "") + juce::String (juce::roundToInt (cents)) + " c sung",
                        { 1040, 304, 136, 26 }, 14.0f, juce::Colours::white);
        }
        const double hz = hf::midiToHz (det, proc.apvts.getRawParameterValue ("a4")->load());
        juce::String line = voiced ? juce::String (hz, 1) + " Hz   |   correction " + (proc.uiCorrection.load() >= 0 ? "+" : "")
                                       + juce::String (juce::roundToInt (proc.uiCorrection.load())) + " c   |   confidence "
                                       + juce::String (juce::roundToInt (proc.uiConfidence.load() * 100)) + "%"
                                   : juce::String ("waiting for a voiced note...");
        shadowText (g, line, { 730, 332, 446, 20 }, 13.0f, juce::Colours::white.withAlpha (0.9f));
    }

    // voice lane notes
    const int mode = (int) proc.apvts.getRawParameterValue ("harmMode")->load();
    for (int v = 0; v < hf::kVoices; ++v)
    {
        const int x0 = 24 + v * 196;
        const bool on = proc.apvts.getRawParameterValue ("v" + juce::String (v + 1) + "on")->load() > 0.5f;
        const float m = proc.uiVoiceMidi[(size_t) v].load();
        const juce::String txt = (on && proc.uiVoiced.load() && m > 0) ? HarmonyForgeProcessor::noteName ((int) std::lround (m)) : juce::String ("--");
        shadowText (g, txt, { x0 + 104, 410, 84, 26 }, 18.0f, laneColours[v], juce::Justification::centredRight);
        g.setColour (laneColours[v].withAlpha (0.55f));
        g.fillRect (x0, 640, 188, 3);
    }
    juce::ignoreUnused (mode);

    // engine readout
    {
        const double ms = 1000.0 * proc.getLatencySamples() / juce::jmax (1.0, proc.getSampleRate());
        const float pk = proc.uiOutPeak.load();
        shadowText (g, "LATENCY  " + juce::String (ms, 1) + " ms (" + juce::String (proc.getLatencySamples()) + " smp)", { 914, 618, 262, 18 }, 12.0f, juce::Colours::white);
        shadowText (g, "DSP LOAD  " + juce::String (proc.uiCpu.load(), 1) + " %", { 914, 638, 262, 18 }, 12.0f, juce::Colours::white);
        shadowText (g, "OUT PEAK  " + (pk > 1e-5f ? juce::String (juce::Decibels::gainToDecibels (pk), 1) + " dB" : juce::String ("-inf")),
                    { 914, 658, 262, 18 }, 12.0f, juce::Colours::white);
    }

    // footer
    shadowText (g, juce::String::fromUTF8 ("\xc2\xa9 2026 Danvion Michael Grant \xe2\x80\x94 all rights reserved"), { 24, 684, 520, 20 }, 13.0f, juce::Colours::white.withAlpha (0.9f));
    shadowText (g, "v1.0.0", { 700, 684, 100, 20 }, 12.0f, juce::Colours::white.withAlpha (0.6f), juce::Justification::centredRight);
}

void HarmonyForgeEditor::timerCallback()
{
    int s1, z1, s2, z2;
    const int ready = proc.graphFifo.getNumReady();
    proc.graphFifo.prepareToRead (ready, s1, z1, s2, z2);
    for (int i = 0; i < z1; ++i) graph.push (proc.graphData[(size_t) (s1 + i)]);
    for (int i = 0; i < z2; ++i) graph.push (proc.graphData[(size_t) (s2 + i)]);
    proc.graphFifo.finishedRead (z1 + z2);

    const int mode = (int) proc.apvts.getRawParameterValue ("harmMode")->load();
    for (auto& vu : voices)
    {
        vu.interval.setVisible (mode == 0);
        vu.semis.setVisible (mode == 1);
        vu.midiInfo.setVisible (mode == 2);
    }
    const bool custom = (int) proc.apvts.getRawParameterValue ("scale")->load() == hf::Custom;
    for (auto& b : noteButtons) b.setAlpha (custom ? 1.0f : 0.45f);

    graph.repaint();
    repaint (0, 120, 600, 20);
    repaint (600, 296, 600, 64);
    repaint (0, 400, 820, 40);
    repaint (900, 610, 300, 70);
}
