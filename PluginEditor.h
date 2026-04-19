#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

// ============================================================
// Lime Cordial colour palette
// ============================================================
static const juce::Colour lcBg      { 0xff060f00 }; // Very dark green-black
static const juce::Colour lcLime    { 0xffAEEA00 }; // Phosphorescent lime
static const juce::Colour lcFace    { 0xff22cc22 }; // Entry tier green
static const juce::Colour lcPanel   { 0xff0e1e00 }; // Dark panel
static const juce::Colour lcPanelMid{ 0xff172800 }; // Slightly lighter panel
static const juce::Colour lcBorder  { 0xff2e5200 }; // Panel border
static const juce::Colour lcSteel   { 0xff7a9a50 }; // Muted lime-grey text
static const juce::Colour lcMeterBg { 0xffe6f0c0 }; // Parchment (lime tint)
static const juce::Colour lcText    { 0xffd8e8a0 }; // Warm lime text
static const juce::Colour lcSolo    { 0xffffd700 }; // Yellow solo
static const juce::Colour lcSC      { 0xff00cccc }; // Cyan sidechain
static const juce::Colour lcLink    { 0xffAEEA00 }; // Lime link button (active)

// Per-band accent colours — same as Squashed
static const juce::Colour lcBandColour[LC_NUM_BANDS] = {
    juce::Colour (0xff4488ff),  // SUB    — blue
    juce::Colour (0xff00ccaa),  // BASS   — cyan
    juce::Colour (0xffaacc00),  // LO-MID — yellow-green
    juce::Colour (0xffffaa00),  // HI-MID — yellow
    juce::Colour (0xffff5566),  // TREBLE — red
};

// Band labels
static const char* lcBandNames[LC_NUM_BANDS] = { "SUB", "BASS", "LO-MID", "HI-MID", "TREBLE" };

//==============================================================================
// Vertical GR meter
class LcGrBarMeter : public juce::Component, public juce::Timer
{
public:
    LcGrBarMeter() { startTimerHz (30); }
    ~LcGrBarMeter() override { stopTimer(); }
    void setGainReduction (float gr) { targetGR = juce::jlimit (0.0f, 1.0f, gr); }
    void setRangeDB (float db) { rangeDB = db; repaint(); }
    void setBandColour (juce::Colour c) { bandCol = c; repaint(); }
    void paint (juce::Graphics&) override;
    void timerCallback() override { currentGR += (targetGR - currentGR) * 0.25f; repaint(); }

private:
    float targetGR  = 0.0f;
    float currentGR = 0.0f;
    float rangeDB   = 20.0f;
    juce::Colour bandCol { lcLime };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LcGrBarMeter)
};

//==============================================================================
// Lime knob LAF — colour-parameterised like Squashed
class LcKnobLAF : public juce::LookAndFeel_V4
{
public:
    LcKnobLAF() {}
    void setColour (juce::Colour c) { knobCol = c; }
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h,
                           float sliderPos, float startAngle, float endAngle,
                           juce::Slider&) override;
private:
    juce::Colour knobCol { lcLime };
};

//==============================================================================
// Generic toggle button LAF — colour-parameterised
class LcButtonLAF : public juce::LookAndFeel_V4
{
public:
    explicit LcButtonLAF (juce::Colour activeCol) : activeColour (activeCol) {}
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText       (juce::Graphics&, juce::TextButton&, bool, bool) override;
private:
    juce::Colour activeColour;
};

//==============================================================================
// Preset struct
struct LcPreset
{
    juce::String name;
    float output, mix, softclip;
    struct Band { float thresh, ratio, attack, release, drive, link, on; } bands[LC_NUM_BANDS];
};

//==============================================================================
// Preset bar
class LcPresetBar : public juce::Component
{
public:
    LcPresetBar();
    ~LcPresetBar() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    std::function<void(int)> onPresetSelected;

private:
    juce::OwnedArray<juce::TextButton> presetButtons;
    LcButtonLAF buttonLAF { lcLime };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LcPresetBar)
};

//==============================================================================
// Per-band strip
class LcBandStrip : public juce::Component
{
public:
    LcBandStrip (LimeCordialAudioProcessor& p, int bandIndex);
    ~LcBandStrip() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void updateMeter (float gr) { meter.setGainReduction (gr); }
    void setMeterRange (float db) { meter.setRangeDB (db); }

private:
    LimeCordialAudioProcessor& processor;
    int bandIdx;
    juce::Colour bandCol;

    juce::Label      nameLabel;
    LcGrBarMeter     meter;

    // Knobs: THRESH, RATIO (per-band!), ATTACK, RELEASE, DRIVE, LINK
    juce::Slider     threshSlider, ratioSlider, attackSlider, releaseSlider, driveSlider, linkSlider;
    juce::Label      threshLabel, ratioLabel, attackLabel, releaseLabel, driveLabel, linkLabel;
    juce::Label      threshValue, ratioValue, attackValue, releaseValue, driveValue, linkValue;

    juce::TextButton onButton   { "ON" };
    juce::TextButton soloButton { "S" };
    juce::TextButton scButton   { "SC" };

    LcKnobLAF   knobLAF;
    LcButtonLAF onLAF    { lcLime };
    LcButtonLAF soloLAF  { lcSolo };
    LcButtonLAF scLAF    { lcSC };

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
        threshAtt, ratioAtt, attackAtt, releaseAtt, driveAtt, linkAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>
        onAtt, soloAtt, scAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LcBandStrip)
};

//==============================================================================
class LimeCordialAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    LimeCordialAudioProcessorEditor (LimeCordialAudioProcessor&);
    ~LimeCordialAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    LimeCordialAudioProcessor& audioProcessor;

    juce::Label titleLabel, subtitleLabel, emojiLabel;

    LcBandStrip strips[LC_NUM_BANDS] = {
        LcBandStrip (audioProcessor, 0),
        LcBandStrip (audioProcessor, 1),
        LcBandStrip (audioProcessor, 2),
        LcBandStrip (audioProcessor, 3),
        LcBandStrip (audioProcessor, 4)
    };

    juce::Label xoverLabels[LC_NUM_BANDS - 1];

    // Global controls
    juce::Slider outputSlider, mixSlider;
    juce::Label  outputLabel,  mixLabel;
    juce::Label  outputValue,  mixValue;

    juce::TextButton softClipButton { "SOFT CLIP" };
    juce::TextButton bypassButton { "BYPASS" };
    juce::TextButton rangeButton    { "20dB" };
    juce::Label bypassLabel;
    float            meterRangeDB   = 20.0f;

    std::unique_ptr<LcPresetBar> presetBar;

    juce::Label footerLabel;

    LcKnobLAF   knobLAF;
    LcButtonLAF softClipLAF { lcLime };
    LcButtonLAF bypassLAF { lcLime };
    LcButtonLAF rangeLAF    { lcLime };

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputAtt, mixAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> softClipAtt, bypassAtt;

    void loadPreset (int index);

    // Lightning
    juce::Random rng { 42LL };
    void drawLightning (juce::Graphics&);
    void drawLightningBranch (juce::Graphics&, float x1, float y1, float angleDeg,
                              float length, float thickness, int depth);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LimeCordialAudioProcessorEditor)
};
