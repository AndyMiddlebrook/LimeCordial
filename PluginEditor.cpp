#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
// LcGrBarMeter

// Arc GR meter — identical logic to Squashed's GrBarMeter
void LcGrBarMeter::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    float W = b.getWidth();
    float H = b.getHeight();

    g.setColour (juce::Colour (0xff050800));
    g.fillRoundedRectangle (b, 4.0f);
    g.setColour (bandCol.withAlpha (0.4f));
    g.drawRoundedRectangle (b.reduced (0.5f), 4.0f, 1.0f);

    const float cx         = W * 0.5f;
    const float cy         = H - 5.0f;
    const float R          = juce::jmin (W * 0.5f - 3.0f, H - 8.0f);
    const float startAngle = juce::MathConstants<float>::pi * 1.15f;
    const float endAngle   = juce::MathConstants<float>::pi * 1.85f;
    const float sweep      = endAngle - startAngle;
    const float arcR       = R - 7.0f;
    const float arcThick   = juce::jmax (3.0f, R * 0.14f);

    float grDB = 0.0f;
    if (currentGR > 0.001f)
        grDB = juce::Decibels::gainToDecibels (std::max (1.0f - currentGR, 0.0001f));
    float grFraction = juce::jlimit (0.0f, 1.0f, -grDB / rangeDB);

    const float zoneA = startAngle + 0.45f * sweep;
    const float zoneB = startAngle + 0.72f * sweep;

    auto arcPath = [&](float from, float to, float r) -> juce::Path
    {
        juce::Path p;
        p.addCentredArc (cx, cy, r, r, 0.0f, from, to, true);
        return p;
    };

    juce::PathStrokeType arcStroke (arcThick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    g.setColour (juce::Colour (0xff0a1a0a));
    g.strokePath (arcPath (startAngle, zoneA, arcR), arcStroke);
    g.setColour (juce::Colour (0xff3a2200));
    g.strokePath (arcPath (zoneA, zoneB, arcR), arcStroke);
    g.setColour (juce::Colour (0xff3a0f0f));
    g.strokePath (arcPath (zoneB, endAngle, arcR), arcStroke);

    if (grFraction > 0.002f)
    {
        float activeEnd = startAngle + grFraction * sweep;
        juce::Colour litCol = (grFraction < 0.45f)
            ? bandCol.interpolatedWith (lcLime, grFraction / 0.45f)
            : lcLime.interpolatedWith (juce::Colour (0xffcc2200), (grFraction - 0.45f) / 0.55f);
        g.setColour (litCol.brighter (0.2f));
        g.strokePath (arcPath (startAngle, activeEnd, arcR), arcStroke);
    }

    g.setFont (juce::Font (juce::FontOptions().withHeight (juce::jmax (5.5f, R * 0.13f))));

    struct Tick { float norm; const char* label; bool major; };
    const Tick ticks[] = {
        { 0.0f,  "0",  true  },
        { 0.3f,  "6",  true  },
        { 0.5f,  "10", false },
        { 0.7f,  "15", true  },
        { 1.0f,  "20", true  },
    };

    for (auto& tick : ticks)
    {
        float angle   = startAngle + tick.norm * sweep;
        float sinA    = std::sin (angle);
        float cosA    = std::cos (angle);
        float tickLen = tick.major ? R * 0.18f : R * 0.10f;
        float inner   = R - tickLen;

        g.setColour (juce::Colour (0xff2a4a2a));
        g.setOpacity (tick.major ? 1.0f : 0.6f);
        g.drawLine (cx + cosA * inner, cy + sinA * inner,
                    cx + cosA * R,     cy + sinA * R,
                    tick.major ? 1.0f : 0.6f);

        if (tick.major)
        {
            float labelR = inner - R * 0.15f;
            g.setColour (juce::Colour (0xff507050));
            g.setOpacity (1.0f);
            g.drawText (juce::String (tick.label),
                        (int)(cx + cosA * labelR - 7), (int)(cy + sinA * labelR - 5),
                        14, 10, juce::Justification::centred);
        }
    }

    g.setOpacity (1.0f);

    float needleAngle = startAngle + grFraction * sweep;
    g.setColour (juce::Colours::white.withAlpha (0.88f));
    g.drawLine (cx, cy,
                cx + std::cos (needleAngle) * (R - 2.0f),
                cy + std::sin (needleAngle) * (R - 2.0f),
                1.3f);

    g.setColour (juce::Colour (0xffbbbbbb));
    g.fillEllipse (cx - 2.5f, cy - 2.5f, 5.0f, 5.0f);

    g.setColour (bandCol.withAlpha (0.55f));
    g.setFont (juce::Font (juce::FontOptions().withHeight (juce::jmax (6.0f, R * 0.14f)).withStyle ("Bold")));
    g.drawText ("GR", (int)(cx - 10), 3, 20, 9, juce::Justification::centred);
}

//==============================================================================
// LcKnobLAF

void LcKnobLAF::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                   float sliderPos, float startAngle, float endAngle,
                                   juce::Slider&)
{
    auto bounds = juce::Rectangle<float>((float)x,(float)y,(float)w,(float)h).reduced(3.0f);
    auto centre = bounds.getCentre();
    float radius = bounds.getWidth() * 0.5f;

    g.setColour (lcBorder);
    juce::Path track;
    track.addArc (bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(), startAngle, endAngle, true);
    g.strokePath (track, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    float angle = startAngle + sliderPos * (endAngle - startAngle);
    g.setColour (knobCol);
    juce::Path fill;
    fill.addArc (bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight(), startAngle, angle, true);
    g.strokePath (fill, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (lcPanel);  g.fillEllipse (bounds.reduced(4.0f));
    g.setColour (knobCol);  g.drawEllipse (bounds.reduced(4.0f), 1.2f);

    float dotDist = radius * 0.52f;
    g.setColour (knobCol);
    g.fillEllipse (centre.x + std::sin(angle)*dotDist - 2.5f,
                   centre.y - std::cos(angle)*dotDist - 2.5f, 5.0f, 5.0f);
}

//==============================================================================
// LcButtonLAF

void LcButtonLAF::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                         const juce::Colour&, bool, bool)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(1.5f);
    bool on = button.getToggleState();
    g.setColour (on ? activeColour : lcPanel);
    g.fillRoundedRectangle (bounds, 3.0f);
    g.setColour (on ? activeColour.brighter(0.3f) : lcBorder);
    g.drawRoundedRectangle (bounds, 3.0f, 1.2f);
    if (on)
    {
        g.setColour (activeColour.withAlpha(0.2f));
        g.fillRoundedRectangle (bounds.expanded(3.0f), 5.0f);
    }
}

void LcButtonLAF::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    bool on = button.getToggleState();
    g.setColour (on ? lcBg : lcSteel);
    g.setFont (juce::Font (juce::FontOptions().withHeight(9.0f).withStyle("Bold")));
    g.drawText (button.getButtonText(), button.getLocalBounds(), juce::Justification::centred);
}

//==============================================================================
// LcPresetBar

LcPresetBar::LcPresetBar()
{
    const char* presetNames[] = { "Default", "Drum Glue", "Vocal Commander", "Bass Iron Fist", "The Pumper", "Spectral Glue Light", "Full Spectral Glue" };
    for (int i = 0; i < 7; ++i)
    {
        auto btn = std::make_unique<juce::TextButton> (presetNames[i]);
        btn->setClickingTogglesState (false);
        btn->setLookAndFeel (&buttonLAF);
        btn->onClick = [this, i] { if (onPresetSelected) onPresetSelected (i); };
        addAndMakeVisible (btn.get());
        presetButtons.add (std::move(btn));
    }
}

LcPresetBar::~LcPresetBar()
{
    for (auto* btn : presetButtons)
        btn->setLookAndFeel (nullptr);
}

void LcPresetBar::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced(1.5f);
    g.setColour (lcPanel);
    g.fillRoundedRectangle (b, 3.0f);
    g.setColour (lcBorder);
    g.drawRoundedRectangle (b, 3.0f, 1.0f);
}

void LcPresetBar::resized()
{
    auto area = getLocalBounds().reduced (4);
    const int numPresets = presetButtons.size();
    const int btnW = (area.getWidth() - (numPresets - 1) * 2) / numPresets;
    for (auto* btn : presetButtons)
    {
        btn->setBounds (area.removeFromLeft (btnW).withHeight (getHeight() - 8));
        area.removeFromLeft (2);
    }
}

//==============================================================================
// LcBandStrip

LcBandStrip::LcBandStrip (LimeCordialAudioProcessor& p, int bandIndex)
    : processor (p), bandIdx (bandIndex), bandCol (lcBandColour[bandIndex])
{
    juce::String id (lcBandIds[bandIndex]);

    nameLabel.setText (lcBandNames[bandIndex], juce::dontSendNotification);
    nameLabel.setFont (juce::Font (juce::FontOptions().withHeight(11.0f).withStyle("Bold")));
    nameLabel.setColour (juce::Label::textColourId, bandCol);
    nameLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (nameLabel);

    meter.setBandColour (bandCol);
    addAndMakeVisible (meter);

    knobLAF.setColour (bandCol);

    auto setupKnob = [&](juce::Slider& s)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setLookAndFeel (&knobLAF);
        addAndMakeVisible (s);
    };
    setupKnob (threshSlider);
    setupKnob (ratioSlider);
    setupKnob (attackSlider);
    setupKnob (releaseSlider);
    setupKnob (driveSlider);
    setupKnob (linkSlider);

    auto setupLabel = [&](juce::Label& l, const juce::String& text)
    {
        l.setText (text, juce::dontSendNotification);
        l.setFont (juce::Font (juce::FontOptions().withHeight(9.0f)));
        l.setColour (juce::Label::textColourId, lcSteel);
        l.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (l);
    };
    setupLabel (threshLabel,  "THRESH");
    setupLabel (ratioLabel,   "RATIO");
    setupLabel (attackLabel,  "ATTACK");
    setupLabel (releaseLabel, "RELEASE");
    setupLabel (driveLabel,   "DRIVE");
    setupLabel (linkLabel,    "LINK");

    auto setupValue = [&](juce::Label& l)
    {
        l.setText ("", juce::dontSendNotification);
        l.setFont (juce::Font (juce::FontOptions().withHeight(9.0f)));
        l.setColour (juce::Label::textColourId, lcLime);
        l.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (l);
    };
    setupValue (threshValue);
    setupValue (ratioValue);
    setupValue (attackValue);
    setupValue (releaseValue);
    setupValue (driveValue);
    setupValue (linkValue);

    threshSlider .onValueChange = [this] { threshValue .setText (juce::String(threshSlider .getValue(),1)+"dB",  juce::dontSendNotification); };
    ratioSlider  .onValueChange = [this] { ratioValue  .setText (juce::String(ratioSlider  .getValue(),1)+":1",  juce::dontSendNotification); };
    attackSlider .onValueChange = [this] { attackValue .setText (juce::String((int)attackSlider .getValue())+"ms", juce::dontSendNotification); };
    releaseSlider.onValueChange = [this] { releaseValue.setText (juce::String((int)releaseSlider.getValue())+"ms", juce::dontSendNotification); };
    driveSlider  .onValueChange = [this] { driveValue  .setText (juce::String((int)driveSlider  .getValue())+"%",  juce::dontSendNotification); };
    linkSlider   .onValueChange = [this] { linkValue   .setText (juce::String((int)linkSlider   .getValue())+"%",  juce::dontSendNotification); };

    onButton.setClickingTogglesState (true);   onButton.setLookAndFeel (&onLAF);   addAndMakeVisible (onButton);
    soloButton.setClickingTogglesState (true); soloButton.setLookAndFeel (&soloLAF); addAndMakeVisible (soloButton);
    scButton.setClickingTogglesState (true);   scButton.setLookAndFeel (&scLAF);   addAndMakeVisible (scButton);

    threshAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id+"_thresh",  threshSlider);
    ratioAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id+"_ratio",   ratioSlider);
    attackAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id+"_attack",  attackSlider);
    releaseAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id+"_release", releaseSlider);
    driveAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id+"_drive",   driveSlider);
    linkAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id+"_link",    linkSlider);
    onAtt      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, id+"_on",      onButton);
    soloAtt    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, id+"_solo",    soloButton);
    scAtt      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, id+"_sc",      scButton);

    threshValue .setText (juce::String(threshSlider .getValue(),1)+"dB",  juce::dontSendNotification);
    ratioValue  .setText (juce::String(ratioSlider  .getValue(),1)+":1",  juce::dontSendNotification);
    attackValue .setText (juce::String((int)attackSlider .getValue())+"ms", juce::dontSendNotification);
    releaseValue.setText (juce::String((int)releaseSlider.getValue())+"ms", juce::dontSendNotification);
    driveValue  .setText (juce::String((int)driveSlider  .getValue())+"%",  juce::dontSendNotification);
    linkValue   .setText (juce::String((int)linkSlider   .getValue())+"%",  juce::dontSendNotification);
}

LcBandStrip::~LcBandStrip()
{
    threshSlider .setLookAndFeel (nullptr);
    ratioSlider  .setLookAndFeel (nullptr);
    attackSlider .setLookAndFeel (nullptr);
    releaseSlider.setLookAndFeel (nullptr);
    driveSlider  .setLookAndFeel (nullptr);
    linkSlider   .setLookAndFeel (nullptr);
    onButton     .setLookAndFeel (nullptr);
    soloButton   .setLookAndFeel (nullptr);
    scButton     .setLookAndFeel (nullptr);
}

void LcBandStrip::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (lcPanel);
    g.fillRoundedRectangle (b, 4.0f);
    g.setColour (lcBorder);
    g.drawRoundedRectangle (b.reduced(0.5f), 4.0f, 1.0f);

    // Highlight the LINK knob area with a subtle lime tint so users notice it
    auto area = getLocalBounds().reduced(4);
    // We'll just draw a faint lime line above the LINK section — the resized()
    // logic puts LINK last in the strip, so approximate its Y position
    // (actual highlight drawn after resized sets positions — paint is fine here)
}

void LcBandStrip::resized()
{
    auto area = getLocalBounds().reduced (4);
    const int w = area.getWidth();

    nameLabel.setBounds (area.removeFromTop (16));
    meter.setBounds (area.removeFromTop (70));
    area.removeFromTop (4);

    // Button row: ON | S | SC
    auto buttonRow = area.removeFromTop (18);
    int bw = (buttonRow.getWidth() - 4) / 3;
    onButton  .setBounds (buttonRow.removeFromLeft (bw).withSizeKeepingCentre (bw-2, 16));
    soloButton.setBounds (buttonRow.removeFromLeft (bw).withSizeKeepingCentre (bw-2, 16));
    scButton  .setBounds (buttonRow.withSizeKeepingCentre (bw-2, 16));
    area.removeFromTop (6);

    const int knobW = juce::jmin (w, 48);
    const int kx    = (w - knobW) / 2;

    auto placeKnob = [&](juce::Slider& s, juce::Label& lbl, juce::Label& val, int gap = 4)
    {
        auto row = area.removeFromTop (knobW);
        s.setBounds (kx, row.getY(), knobW, knobW);
        area.removeFromTop (2);
        lbl.setBounds (area.removeFromTop (11));
        val.setBounds (area.removeFromTop (10));
        area.removeFromTop (gap);
    };

    placeKnob (threshSlider,  threshLabel,  threshValue);
    placeKnob (ratioSlider,   ratioLabel,   ratioValue);
    placeKnob (attackSlider,  attackLabel,  attackValue);
    placeKnob (releaseSlider, releaseLabel, releaseValue);
    placeKnob (driveSlider,   driveLabel,   driveValue);

    // LINK knob — separated by a slightly larger gap to distinguish it visually
    area.removeFromTop (4);
    placeKnob (linkSlider, linkLabel, linkValue, 2);
}

//==============================================================================
// Editor

LimeCordialAudioProcessorEditor::LimeCordialAudioProcessorEditor (LimeCordialAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Emoji 🍋
    emojiLabel.setText (juce::CharPointer_UTF8 ("\xf0\x9f\x8d\x8b"), juce::dontSendNotification);
    emojiLabel.setFont (juce::Font (juce::FontOptions().withHeight(28.0f)));
    emojiLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (emojiLabel);

    titleLabel.setText ("LIME CORDIAL", juce::dontSendNotification);
    titleLabel.setFont (juce::Font (juce::FontOptions().withHeight(22.0f).withStyle("Bold")));
    titleLabel.setColour (juce::Label::textColourId, lcLime);
    titleLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (titleLabel);

    subtitleLabel.setText (
        juce::CharPointer_UTF8 ("Meta-Multiband Compressor \xc2\xb7 Spectral Glue \xc2\xb7 The Physics of Sound"),
        juce::dontSendNotification);
    subtitleLabel.setFont (juce::Font (juce::FontOptions().withHeight(11.0f)));
    subtitleLabel.setColour (juce::Label::textColourId, lcSteel);
    subtitleLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (subtitleLabel);

    for (int b = 0; b < LC_NUM_BANDS; ++b)
        addAndMakeVisible (strips[b]);

    const char* xoverDefaults[LC_NUM_BANDS-1] = { "80 Hz", "320 Hz", "1.2 kHz", "5 kHz" };
    for (int x = 0; x < LC_NUM_BANDS-1; ++x)
    {
        xoverLabels[x].setText (xoverDefaults[x], juce::dontSendNotification);
        xoverLabels[x].setFont (juce::Font (juce::FontOptions().withHeight(9.0f)));
        xoverLabels[x].setColour (juce::Label::textColourId, lcLime);
        xoverLabels[x].setJustificationType (juce::Justification::centred);
        addAndMakeVisible (xoverLabels[x]);
    }

    auto setupKnob = [&](juce::Slider& s)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setLookAndFeel (&knobLAF);
        addAndMakeVisible (s);
    };
    setupKnob (outputSlider);
    setupKnob (mixSlider);

    auto setupLabel = [&](juce::Label& l, const juce::String& text)
    {
        l.setText (text, juce::dontSendNotification);
        l.setFont (juce::Font (juce::FontOptions().withHeight(10.0f)));
        l.setColour (juce::Label::textColourId, lcSteel);
        l.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (l);
    };
    setupLabel (outputLabel, "OUTPUT");
    setupLabel (mixLabel,    "MIX");

    auto setupValue = [&](juce::Label& l)
    {
        l.setText ("", juce::dontSendNotification);
        l.setFont (juce::Font (juce::FontOptions().withHeight(10.0f)));
        l.setColour (juce::Label::textColourId, lcLime);
        l.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (l);
    };
    setupValue (outputValue);
    setupValue (mixValue);

    outputSlider.onValueChange = [this] { outputValue.setText (juce::String(outputSlider.getValue(),1)+"dB", juce::dontSendNotification); };
    mixSlider   .onValueChange = [this] { mixValue   .setText (juce::String((int)mixSlider.getValue())+"%",  juce::dontSendNotification); };

    softClipButton.setClickingTogglesState (true);
    softClipButton.setLookAndFeel (&softClipLAF);
    addAndMakeVisible (softClipButton);

    bypassButton.setClickingTogglesState (true);
    bypassButton.setLookAndFeel (&bypassLAF);
    addAndMakeVisible (bypassButton);

    bypassLabel.setText ("BYPASS", juce::dontSendNotification);
    bypassLabel.setFont (juce::Font (juce::FontOptions().withHeight(9.0f)));
    bypassLabel.setColour (juce::Label::textColourId, lcSteel);
    bypassLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (bypassLabel);

    presetBar = std::make_unique<LcPresetBar>();
    presetBar->onPresetSelected = [this] (int idx) { loadPreset (idx); };
    addAndMakeVisible (presetBar.get());

    rangeButton.setClickingTogglesState (true);
    rangeButton.setLookAndFeel (&rangeLAF);
    rangeButton.onClick = [this]
    {
        meterRangeDB = (meterRangeDB < 30.0f) ? 40.0f : 20.0f;
        rangeButton.setButtonText (meterRangeDB < 30.0f ? "20dB" : "40dB");
        for (int b = 0; b < LC_NUM_BANDS; ++b)
            strips[b].setMeterRange (meterRangeDB);
    };
    addAndMakeVisible (rangeButton);

    footerLabel.setText ("The Physics of Sound", juce::dontSendNotification);
    footerLabel.setFont (juce::Font (juce::FontOptions().withHeight(10.0f)));
    footerLabel.setColour (juce::Label::textColourId, juce::Colour(0xff1a3a00));
    footerLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (footerLabel);

    outputAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "output",   outputSlider);
    mixAtt      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "mix",      mixSlider);
    softClipAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "softclip", softClipButton);
    bypassAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "bypass",   bypassButton);

    outputValue.setText (juce::String(outputSlider.getValue(),1)+"dB", juce::dontSendNotification);
    mixValue   .setText (juce::String((int)mixSlider.getValue())+"%",  juce::dontSendNotification);

    startTimerHz (30);
    setSize (760, 720);
}

LimeCordialAudioProcessorEditor::~LimeCordialAudioProcessorEditor()
{
    outputSlider   .setLookAndFeel (nullptr);
    mixSlider      .setLookAndFeel (nullptr);
    softClipButton .setLookAndFeel (nullptr);
    bypassButton   .setLookAndFeel (nullptr);
    rangeButton    .setLookAndFeel (nullptr);
}

void LimeCordialAudioProcessorEditor::timerCallback()
{
    for (int b = 0; b < LC_NUM_BANDS; ++b)
        strips[b].updateMeter (audioProcessor.bands[b].gainReductionMeter.load());
}

void LimeCordialAudioProcessorEditor::drawLightningBranch (
    juce::Graphics& g, float x1, float y1, float angleDeg, float length, float thickness, int depth)
{
    if (depth <= 0 || length < 4.0f) return;
    float rad = angleDeg * (juce::MathConstants<float>::pi / 180.0f);
    float x2 = x1 + std::sin(rad)*length, y2 = y1 + std::cos(rad)*length;
    juce::Path seg; seg.startNewSubPath(x1,y1); seg.lineTo(x2,y2);
    g.setColour (lcLime);
    g.strokePath (seg, juce::PathStrokeType(std::max(thickness,0.3f)));
    float spread = 15.0f + rng.nextFloat()*20.0f;
    float child  = length*(0.55f+rng.nextFloat()*0.15f);
    drawLightningBranch(g,x2,y2,angleDeg+spread,child,thickness-0.5f,depth-1);
    drawLightningBranch(g,x2,y2,angleDeg-spread,child,thickness-0.5f,depth-1);
}

void LimeCordialAudioProcessorEditor::drawLightning (juce::Graphics& g)
{
    rng.setSeed (42LL);
    float w = (float)getWidth();
    g.beginTransparencyLayer (0.30f);
    for (int i = 0; i < 3; ++i)
    {
        float sx = 20.0f + rng.nextFloat()*(w-40.0f);
        drawLightningBranch (g, sx, -10.0f+rng.nextFloat()*15.0f,
                             -15.0f+rng.nextFloat()*30.0f,
                             80.0f+rng.nextFloat()*80.0f, 1.5f, 4);
    }
    g.endTransparencyLayer();
}

void LimeCordialAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (lcBg);
    drawLightning (g);

    // Header bar
    g.setColour (lcPanel);
    g.fillRect (0, 0, getWidth(), 58);
    g.setColour (lcBorder);
    g.drawHorizontalLine (58, 0.0f, (float)getWidth());

    // Emoji circle — lime face fill
    g.setColour (lcFace);
    g.fillEllipse (10.0f, 8.0f, 42.0f, 42.0f);
    g.setColour (lcLime);
    g.drawEllipse (10.0f, 8.0f, 42.0f, 42.0f, 2.0f);

    // Bypass LED — top-right, active when NOT bypassed
    if (!bypassButton.getToggleState())
        g.setColour (lcLime);
    else
        g.setColour (lcLime.withAlpha (0.2f));
    g.fillEllipse (736.0f, 22.0f, 14.0f, 14.0f);

    // Global section background
    g.setColour (lcPanel);
    g.fillRect (0, getHeight()-80, getWidth(), 80);
    g.setColour (lcBorder);
    g.drawHorizontalLine (getHeight()-80, 0.0f, (float)getWidth());

    // "SPECTRAL GLUE" label above the LINK row — drawn as a horizontal rule
    // across the bottom quarter of the band area so the user knows what LINK is
    int linkSectionY = getHeight() - 80 - 85; // approximate — below DRIVE row
    g.setColour (lcLime.withAlpha (0.15f));
    g.fillRect (5, linkSectionY, getWidth()-10, 1);
    g.setColour (lcLime.withAlpha (0.5f));
    g.setFont (juce::Font (juce::FontOptions().withHeight(9.0f).withStyle("Bold")));
    g.drawText ("SPECTRAL GLUE", 0, linkSectionY - 12, getWidth(), 11, juce::Justification::centred);
}

void LimeCordialAudioProcessorEditor::resized()
{
    const int W       = getWidth();
    const int headerH = 58;
    const int footerH = 80;
    const int bandAreaY = headerH + 6;
    const int bandAreaH = getHeight() - headerH - footerH - 12;

    emojiLabel   .setBounds (10, 8,  42, 42);
    titleLabel   .setBounds (60, 6,  450, 30);
    subtitleLabel.setBounds (60, 36, 550, 18);

    const int stripW = (W - 10) / LC_NUM_BANDS;
    const int xoverW = 52;

    for (int b = 0; b < LC_NUM_BANDS; ++b)
        strips[b].setBounds (5 + b * stripW, bandAreaY, stripW - 4, bandAreaH);

    for (int x = 0; x < LC_NUM_BANDS - 1; ++x)
    {
        int stripMid = 5 + (x+1)*stripW - 2;
        xoverLabels[x].setBounds (stripMid - xoverW/2, bandAreaY + bandAreaH - 16, xoverW, 14);
    }

    // Global section — OUTPUT, MIX knobs + buttons
    const int globalY = getHeight() - footerH + 6;
    const int knobW   = 52;
    const int spacing = (W - 120) / 3;

    outputSlider.setBounds (spacing*1 - knobW/2, globalY,          knobW, knobW);
    outputLabel .setBounds (spacing*1 - knobW/2, globalY+knobW+2,  knobW, 13);
    outputValue .setBounds (spacing*1 - knobW/2, globalY+knobW+16, knobW, 12);

    mixSlider   .setBounds (spacing*2 - knobW/2, globalY,          knobW, knobW);
    mixLabel    .setBounds (spacing*2 - knobW/2, globalY+knobW+2,  knobW, 13);
    mixValue    .setBounds (spacing*2 - knobW/2, globalY+knobW+16, knobW, 12);

    const int btnX = W - 112;
    const int btnW = 104;
    const int btnH = 22;
    softClipButton.setBounds (btnX, globalY + 4,  btnW, btnH);
    bypassButton  .setBounds (btnX, globalY + 60, btnW, btnH);
    bypassLabel   .setBounds (btnX, globalY + 84, btnW, 14);
    rangeButton   .setBounds (btnX, globalY + 32, btnW, btnH);

    presetBar->setBounds (10, getHeight()-36, W-20, 28);

    footerLabel.setBounds (0, getHeight()-16, W, 14);
}

void LimeCordialAudioProcessorEditor::loadPreset (int index)
{
    const LcPreset presets[] = {
        // Default
        { "Default", 0.0f, 100.0f, 0.0f,
            { { {-25.0f, 4.0f, 10.0f, 100.0f, 0.0f, 0.0f, 1.0f},
                {-25.0f, 4.0f, 10.0f, 100.0f, 0.0f, 0.0f, 1.0f},
                {-25.0f, 4.0f, 10.0f, 100.0f, 0.0f, 0.0f, 1.0f},
                {-25.0f, 4.0f, 10.0f, 100.0f, 0.0f, 0.0f, 1.0f},
                {-25.0f, 4.0f, 10.0f, 100.0f, 0.0f, 0.0f, 1.0f} } }
        },
        // Drum Glue
        { "Drum Glue", 0.0f, 100.0f, 0.0f,
            { { {-20.0f, 2.5f, 5.0f, 50.0f, 10.0f, 100.0f, 1.0f},
                {-22.0f, 3.0f, 8.0f, 60.0f, 15.0f, 100.0f, 1.0f},
                {-24.0f, 3.5f, 10.0f, 80.0f, 5.0f, 0.0f, 1.0f},
                {-26.0f, 4.0f, 10.0f, 100.0f, 0.0f, 0.0f, 1.0f},
                {-25.0f, 4.0f, 10.0f, 100.0f, 0.0f, 0.0f, 1.0f} } }
        },
        // Vocal Commander
        { "Vocal Commander", 2.0f, 100.0f, 1.0f,
            { { {-25.0f, 4.0f, 10.0f, 100.0f, 0.0f, 0.0f, 0.0f},
                {-24.0f, 3.5f, 15.0f, 120.0f, 20.0f, 50.0f, 1.0f},
                {-20.0f, 2.0f, 10.0f, 80.0f, 10.0f, 100.0f, 1.0f},
                {-18.0f, 1.5f, 5.0f, 60.0f, 15.0f, 80.0f, 1.0f},
                {-22.0f, 3.0f, 10.0f, 100.0f, 5.0f, 0.0f, 1.0f} } }
        },
        // Bass Iron Fist
        { "Bass Iron Fist", -3.0f, 90.0f, 1.0f,
            { { {-15.0f, 6.0f, 3.0f, 30.0f, 25.0f, 100.0f, 1.0f},
                {-18.0f, 5.0f, 5.0f, 50.0f, 20.0f, 100.0f, 1.0f},
                {-25.0f, 4.0f, 10.0f, 100.0f, 0.0f, 0.0f, 0.0f},
                {-25.0f, 4.0f, 10.0f, 100.0f, 0.0f, 0.0f, 0.0f},
                {-25.0f, 4.0f, 10.0f, 100.0f, 0.0f, 0.0f, 0.0f} } }
        },
        // The Pumper
        { "The Pumper", 1.0f, 95.0f, 0.0f,
            { { {-20.0f, 3.0f, 20.0f, 150.0f, 30.0f, 100.0f, 1.0f},
                {-22.0f, 3.5f, 20.0f, 150.0f, 25.0f, 100.0f, 1.0f},
                {-24.0f, 4.0f, 15.0f, 120.0f, 20.0f, 50.0f, 1.0f},
                {-25.0f, 4.0f, 10.0f, 100.0f, 10.0f, 0.0f, 1.0f},
                {-25.0f, 4.0f, 10.0f, 100.0f, 5.0f, 0.0f, 1.0f} } }
        },
        // Spectral Glue Light
        { "Spectral Glue Light", 0.5f, 100.0f, 0.0f,
            { { {-22.0f, 2.5f, 10.0f, 80.0f, 5.0f, 100.0f, 1.0f},
                {-23.0f, 2.8f, 10.0f, 90.0f, 5.0f, 100.0f, 1.0f},
                {-24.0f, 3.0f, 10.0f, 100.0f, 5.0f, 100.0f, 1.0f},
                {-24.0f, 3.2f, 10.0f, 100.0f, 5.0f, 100.0f, 1.0f},
                {-23.0f, 3.0f, 10.0f, 100.0f, 5.0f, 50.0f, 1.0f} } }
        },
        // Full Spectral Glue
        { "Full Spectral Glue", 1.5f, 100.0f, 1.0f,
            { { {-20.0f, 3.0f, 8.0f, 70.0f, 8.0f, 100.0f, 1.0f},
                {-21.0f, 3.5f, 8.0f, 80.0f, 8.0f, 100.0f, 1.0f},
                {-22.0f, 3.8f, 8.0f, 90.0f, 8.0f, 100.0f, 1.0f},
                {-23.0f, 4.0f, 8.0f, 100.0f, 8.0f, 100.0f, 1.0f},
                {-22.0f, 3.5f, 8.0f, 100.0f, 8.0f, 50.0f, 1.0f} } }
        }
    };

    if (index < 0 || index > 6) return;
    const LcPreset& p = presets[index];

    audioProcessor.apvts.getParameter ("output")->setValueNotifyingHost (
        (p.output + 24.0f) / 48.0f);
    audioProcessor.apvts.getParameter ("mix")->setValueNotifyingHost (p.mix / 100.0f);
    audioProcessor.apvts.getParameter ("softclip")->setValueNotifyingHost (p.softclip > 0.5f ? 1.0f : 0.0f);

    for (int b = 0; b < LC_NUM_BANDS; ++b)
    {
        auto bandId = juce::String (lcBandIds[b]);
        audioProcessor.apvts.getParameter (bandId + "_thresh")->setValueNotifyingHost (
            (p.bands[b].thresh + 25.0f) / 50.0f);
        audioProcessor.apvts.getParameter (bandId + "_ratio")->setValueNotifyingHost (
            (p.bands[b].ratio - 1.0f) / 19.0f);
        audioProcessor.apvts.getParameter (bandId + "_attack")->setValueNotifyingHost (
            p.bands[b].attack / 200.0f);
        audioProcessor.apvts.getParameter (bandId + "_release")->setValueNotifyingHost (
            p.bands[b].release / 3000.0f);
        audioProcessor.apvts.getParameter (bandId + "_drive")->setValueNotifyingHost (
            p.bands[b].drive / 100.0f);
        audioProcessor.apvts.getParameter (bandId + "_link")->setValueNotifyingHost (
            p.bands[b].link / 100.0f);
        audioProcessor.apvts.getParameter (bandId + "_on")->setValueNotifyingHost (
            p.bands[b].on > 0.5f ? 1.0f : 0.0f);
    }
}
