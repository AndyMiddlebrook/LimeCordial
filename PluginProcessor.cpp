#include "PluginProcessor.h"
#include "PluginEditor.h"

// Band parameter ID prefixes
const char* lcBandIds[LC_NUM_BANDS] = { "sub", "bass", "lomid", "himid", "treble" };

LimeCordialAudioProcessor::LimeCordialAudioProcessor()
    : AudioProcessor (BusesProperties()
                     .withInput  ("Input",     juce::AudioChannelSet::stereo(), true)
                     .withInput  ("Sidechain", juce::AudioChannelSet::stereo(), false)
                     .withOutput ("Output",    juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

LimeCordialAudioProcessor::~LimeCordialAudioProcessor() {}

juce::AudioProcessorValueTreeState::ParameterLayout LimeCordialAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Global parameters
    layout.add (std::make_unique<juce::AudioParameterFloat> ("output",   "Output",   juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f),  0.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("mix",      "Mix",      juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f),   100.0f));
    layout.add (std::make_unique<juce::AudioParameterBool>  ("softclip", "Soft Clip", false));
    layout.add (std::make_unique<juce::AudioParameterBool>  ("bypass",   "Bypass",    false));

    // Per-band parameters — including per-band RATIO and LINK (the cajones)
    for (int b = 0; b < LC_NUM_BANDS; ++b)
    {
        juce::String id (lcBandIds[b]);
        layout.add (std::make_unique<juce::AudioParameterFloat> (id + "_thresh",  "Thresh",  juce::NormalisableRange<float>(-40.0f, 0.0f,    0.1f),  -18.0f));
        layout.add (std::make_unique<juce::AudioParameterFloat> (id + "_ratio",   "Ratio",   juce::NormalisableRange<float>(1.0f,   10.0f,   0.1f),    4.0f));
        layout.add (std::make_unique<juce::AudioParameterFloat> (id + "_attack",  "Attack",  juce::NormalisableRange<float>(1.0f,   200.0f,  1.0f),   10.0f));
        layout.add (std::make_unique<juce::AudioParameterFloat> (id + "_release", "Release", juce::NormalisableRange<float>(10.0f,  2000.0f, 1.0f),  150.0f));
        layout.add (std::make_unique<juce::AudioParameterFloat> (id + "_drive",   "Drive",   juce::NormalisableRange<float>(0.0f,   100.0f,  1.0f),   75.0f));
        // LINK — Spectral Glue: 0 = independent, 100 = fully gang-linked to adjacent bands
        layout.add (std::make_unique<juce::AudioParameterFloat> (id + "_link",    "Link",    juce::NormalisableRange<float>(0.0f,   100.0f,  1.0f),    0.0f));
        layout.add (std::make_unique<juce::AudioParameterBool>  (id + "_on",      "On",      true));
        layout.add (std::make_unique<juce::AudioParameterBool>  (id + "_solo",    "Solo",    false));
        layout.add (std::make_unique<juce::AudioParameterBool>  (id + "_sc",      "Sidechain", false));
    }

    return layout;
}

void LimeCordialAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = sampleRate;
    spec.maximumBlockSize = (juce::uint32) samplesPerBlock;
    spec.numChannels      = 2;

    for (int b = 0; b < LC_NUM_BANDS; ++b)
    {
        bands[b].lpFilter.prepare (spec);
        bands[b].hpFilter.prepare (spec);
        bands[b].shelf   .prepare (spec);

        bands[b].shelfGain.reset (sampleRate, 0.02);
        bands[b].shelfGain.setCurrentAndTargetValue (1.0f);
        bands[b].env = 0.0f;
    }

    updateFilters();
}

void LimeCordialAudioProcessor::updateFilters()
{
    *bands[0].lpFilter.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass  (currentSampleRate, crossovers[0], 0.707f);
    *bands[0].hpFilter.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (currentSampleRate, 20.0f,         0.707f);

    for (int b = 1; b < LC_NUM_BANDS - 1; ++b)
    {
        *bands[b].lpFilter.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass  (currentSampleRate, crossovers[b],     0.707f);
        *bands[b].hpFilter.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (currentSampleRate, crossovers[b - 1], 0.707f);
    }

    *bands[LC_NUM_BANDS-1].lpFilter.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass  (currentSampleRate, float(currentSampleRate * 0.45), 0.707f);
    *bands[LC_NUM_BANDS-1].hpFilter.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (currentSampleRate, crossovers[LC_NUM_BANDS - 2],    0.707f);

    float shelfFreqs[LC_NUM_BANDS] = { 40.0f, 160.0f, 700.0f, 2500.0f, 10000.0f };

    *bands[0].shelf.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf  (currentSampleRate, shelfFreqs[0], 0.707f, 1.0f);
    *bands[1].shelf.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf  (currentSampleRate, shelfFreqs[1], 0.707f, 1.0f);
    *bands[2].shelf.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (currentSampleRate, shelfFreqs[2], 1.0f,   1.0f);
    *bands[3].shelf.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (currentSampleRate, shelfFreqs[3], 0.707f, 1.0f);
    *bands[4].shelf.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (currentSampleRate, shelfFreqs[4], 0.707f, 1.0f);
}

void LimeCordialAudioProcessor::releaseResources() {}

bool LimeCordialAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    if (layouts.getMainInputChannelSet()  != juce::AudioChannelSet::stereo()) return false;
    const auto& sc = layouts.getChannelSet (true, 1);
    if (!sc.isDisabled() && sc != juce::AudioChannelSet::stereo()) return false;
    return true;
}

void LimeCordialAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // Bypass
    if (*apvts.getRawParameterValue ("bypass") > 0.5f) return;

    const int numSamples = buffer.getNumSamples();

    const float outputDB = *apvts.getRawParameterValue ("output");
    const float mix      = *apvts.getRawParameterValue ("mix") / 100.0f;

    inputLevelL.store (buffer.getMagnitude (0, 0, numSamples));
    inputLevelR.store (buffer.getMagnitude (1, 0, numSamples));

    // Dry copy for parallel mix
    juce::AudioBuffer<float> dryBuffer (2, numSamples);
    for (int ch = 0; ch < 2; ++ch)
        dryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);

    // Pre-scan: solo state
    bool anySoloed = false;
    bool isSoloed[LC_NUM_BANDS] = {};
    for (int b = 0; b < LC_NUM_BANDS; ++b)
    {
        isSoloed[b] = *apvts.getRawParameterValue (juce::String (lcBandIds[b]) + "_solo") > 0.5f;
        if (isSoloed[b]) anySoloed = true;
    }

    // -----------------------------------------------------------------------
    // PASS 1 — compute raw RMS envelope for every band (needed for LINK calc)
    // -----------------------------------------------------------------------
    float rawEnv[LC_NUM_BANDS] = {};

    for (int b = 0; b < LC_NUM_BANDS; ++b)
    {
        juce::String id (lcBandIds[b]);
        const bool on     = *apvts.getRawParameterValue (id + "_on") > 0.5f;
        const bool bypass = !on || (anySoloed && !isSoloed[b]);

        if (bypass) { rawEnv[b] = 0.0f; continue; }

        const float attackMs  = *apvts.getRawParameterValue (id + "_attack");
        const float releaseMs = *apvts.getRawParameterValue (id + "_release");
        const float attackCoeff = std::exp (-1.0f / (float(currentSampleRate) * attackMs  * 0.001f));
        const float relCoeff    = std::exp (-1.0f / (float(currentSampleRate) * releaseMs * 0.001f));

        // Detector source
        const bool scEnabled = *apvts.getRawParameterValue (id + "_sc") > 0.5f
                               && getTotalNumInputChannels() > 2;

        juce::AudioBuffer<float> detBuf (2, numSamples);
        if (scEnabled)
        {
            auto scBuf = getBusBuffer (buffer, true, 1);
            bool hasSignal = false;
            for (int ch = 0; ch < scBuf.getNumChannels() && !hasSignal; ++ch)
            {
                const float* d = scBuf.getReadPointer (ch);
                for (int i = 0; i < numSamples; ++i)
                    if (std::abs (d[i]) > 1e-6f) { hasSignal = true; break; }
            }
            if (hasSignal)
            {
                int scChs = std::min (2, scBuf.getNumChannels());
                for (int ch = 0; ch < scChs; ++ch)
                    detBuf.copyFrom (ch, 0, scBuf, ch, 0, numSamples);
                if (scChs < 2)
                    detBuf.copyFrom (1, 0, detBuf, 0, 0, numSamples);
            }
            else
            {
                for (int ch = 0; ch < 2; ++ch)
                    detBuf.copyFrom (ch, 0, buffer, ch, 0, numSamples);
            }
        }
        else
        {
            for (int ch = 0; ch < 2; ++ch)
                detBuf.copyFrom (ch, 0, buffer, ch, 0, numSamples);
        }

        // Band-limit the detector copy
        {
            juce::dsp::AudioBlock<float> block (detBuf);
            juce::dsp::ProcessContextReplacing<float> ctx (block);
            bands[b].lpFilter.process (ctx);
        }
        {
            juce::dsp::AudioBlock<float> block (detBuf);
            juce::dsp::ProcessContextReplacing<float> ctx (block);
            bands[b].hpFilter.process (ctx);
        }

        // RMS
        float rms = 0.0f;
        for (int ch = 0; ch < 2; ++ch)
        {
            const float* data = detBuf.getReadPointer (ch);
            for (int i = 0; i < numSamples; ++i) rms += data[i] * data[i];
        }
        rms = std::sqrt (rms / float(numSamples * 2));
        bands[b].inputLevelMeter.store (rms);

        // Envelope follower
        float& env = bands[b].env;
        if (rms > env) env = attackCoeff * env + (1.0f - attackCoeff) * rms;
        else           env = relCoeff    * env + (1.0f - relCoeff)    * rms;

        rawEnv[b] = env;
    }

    // -----------------------------------------------------------------------
    // SPECTRAL GLUE — blend each band's envelope with its neighbours
    // effective_env[b] = (1-link)*rawEnv[b] + link*avg(adjacent rawEnvs)
    // -----------------------------------------------------------------------
    float effectiveEnv[LC_NUM_BANDS];
    for (int b = 0; b < LC_NUM_BANDS; ++b)
    {
        const float link = *apvts.getRawParameterValue (juce::String (lcBandIds[b]) + "_link") / 100.0f;

        if (link < 0.001f)
        {
            effectiveEnv[b] = rawEnv[b];
        }
        else
        {
            // Average of available adjacent bands
            float neighbourSum   = 0.0f;
            int   neighbourCount = 0;
            if (b > 0)              { neighbourSum += rawEnv[b-1]; ++neighbourCount; }
            if (b < LC_NUM_BANDS-1) { neighbourSum += rawEnv[b+1]; ++neighbourCount; }
            float neighbourAvg = (neighbourCount > 0) ? neighbourSum / float(neighbourCount) : rawEnv[b];
            effectiveEnv[b] = (1.0f - link) * rawEnv[b] + link * neighbourAvg;
        }
    }

    // -----------------------------------------------------------------------
    // PASS 2 — compute gain reduction and apply shelf filters to audio path
    // -----------------------------------------------------------------------
    float shelfFreqs[LC_NUM_BANDS] = { 40.0f, 160.0f, 700.0f, 2500.0f, 10000.0f };

    for (int b = 0; b < LC_NUM_BANDS; ++b)
    {
        juce::String id (lcBandIds[b]);
        const bool on     = *apvts.getRawParameterValue (id + "_on") > 0.5f;
        const bool bypass = !on || (anySoloed && !isSoloed[b]);

        if (bypass)
        {
            bands[b].gainReductionMeter.store (0.0f);
            bands[b].shelfGain.setTargetValue (1.0f);
        }
        else
        {
            // Per-band ratio — the cajones feature
            const float threshDB = *apvts.getRawParameterValue (id + "_thresh");
            const float ratio    = *apvts.getRawParameterValue (id + "_ratio");
            const float drive    = *apvts.getRawParameterValue (id + "_drive") / 100.0f;

            const float threshLin = juce::Decibels::decibelsToGain (threshDB);

            float grLin = 1.0f;
            if (effectiveEnv[b] > threshLin)
            {
                float envDB = juce::Decibels::gainToDecibels (effectiveEnv[b]);
                float grDB  = (envDB - threshDB) * (1.0f - 1.0f / ratio);
                grLin = juce::Decibels::decibelsToGain (-grDB);
                grLin = juce::jlimit (0.1f, 1.0f, grLin);
            }

            float drivenGR = 1.0f - (1.0f - grLin) * drive;
            bands[b].shelfGain.setTargetValue (juce::jlimit (0.1f, 1.0f, drivenGR));
            bands[b].gainReductionMeter.store (1.0f - drivenGR);
        }

        // Apply smoothed shelf gain to audio path
        float sg = bands[b].shelfGain.getNextValue();

        if (b == 0)      *bands[b].shelf.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf  (currentSampleRate, shelfFreqs[b], 0.707f, sg);
        else if (b == 1) *bands[b].shelf.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf  (currentSampleRate, shelfFreqs[b], 0.707f, sg);
        else if (b == 2) *bands[b].shelf.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (currentSampleRate, shelfFreqs[b], 1.0f,   sg);
        else if (b == 3) *bands[b].shelf.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (currentSampleRate, shelfFreqs[b], 0.707f, sg);
        else             *bands[b].shelf.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (currentSampleRate, shelfFreqs[b], 0.707f, sg);

        {
            juce::dsp::AudioBlock<float> block (buffer);
            juce::dsp::ProcessContextReplacing<float> ctx (block);
            bands[b].shelf.process (ctx);
        }
    }

    // Output gain
    float outputLin = juce::Decibels::decibelsToGain (outputDB);
    for (int ch = 0; ch < 2; ++ch)
    {
        auto* data = buffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i) data[i] *= outputLin;
    }

    // Optional soft clip — smooth knee above 0.9 (-0.92dBFS)
    if (*apvts.getRawParameterValue ("softclip") > 0.5f)
    {
        const float knee = 0.9f;
        for (int ch = 0; ch < 2; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            for (int i = 0; i < numSamples; ++i)
            {
                float ax = std::abs (data[i]);
                if (ax > knee)
                {
                    float excess = (ax - knee) / (1.0f - knee);
                    float sign   = data[i] > 0.0f ? 1.0f : -1.0f;
                    data[i] = sign * (knee + (1.0f - knee) * excess / (1.0f + excess));
                }
            }
        }
    }

    // Parallel mix
    if (mix < 0.9999f)
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            auto* out = buffer   .getWritePointer (ch);
            auto* dry = dryBuffer.getReadPointer  (ch);
            for (int i = 0; i < numSamples; ++i)
                out[i] = out[i] * mix + dry[i] * (1.0f - mix);
        }
    }
}

juce::AudioProcessorEditor* LimeCordialAudioProcessor::createEditor()
{
    return new LimeCordialAudioProcessorEditor (*this);
}

void LimeCordialAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void LimeCordialAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LimeCordialAudioProcessor();
}
