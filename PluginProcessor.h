#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

static constexpr int LC_NUM_BANDS = 5;

extern const char* lcBandIds[LC_NUM_BANDS];

// Per-band state — audio thread only
struct LcBandState
{
    // Detector filters — band-limited copies (never touch the audio path)
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> lpFilter;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> hpFilter;

    // RMS envelope follower output
    float env = 0.0f;

    // Dynamic shelf gain on main signal (smoothed)
    juce::SmoothedValue<float> shelfGain;

    // Dynamic shelf / peak filter on main signal
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> shelf;

    // Meter outputs — written audio thread, read UI thread
    std::atomic<float> gainReductionMeter { 0.0f };
    std::atomic<float> inputLevelMeter    { 0.0f };
};

class LimeCordialAudioProcessor : public juce::AudioProcessor
{
public:
    LimeCordialAudioProcessor();
    ~LimeCordialAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi()  const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // Per-band state (accessed by editor for meters)
    LcBandState bands[LC_NUM_BANDS];

    // Input level meters
    std::atomic<float> inputLevelL { 0.0f };
    std::atomic<float> inputLevelR { 0.0f };

    // Crossover frequencies (Hz)
    // SUB | BASS | LO-MID | HI-MID | TREBLE
    float crossovers[LC_NUM_BANDS - 1] = { 80.0f, 320.0f, 1200.0f, 5000.0f };

    double currentSampleRate = 44100.0;

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void updateFilters();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LimeCordialAudioProcessor)
};
