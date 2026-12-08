#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
JMBTriadAudioProcessor::JMBTriadAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createParameterLayout())
{
}

JMBTriadAudioProcessor::~JMBTriadAudioProcessor() = default;

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout JMBTriadAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Master
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID ("inputGain", 1), "Input Gain",
        juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f), 0.0f,
        juce::String(), juce::AudioProcessorParameter::genericParameter,
        [] (float v, int) { return juce::String (v, 1) + " dB"; }, nullptr));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID ("outputGain", 1), "Output Gain",
        juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f), 0.0f,
        juce::String(), juce::AudioProcessorParameter::genericParameter,
        [] (float v, int) { return juce::String (v, 1) + " dB"; }, nullptr));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID ("bypass", 1), "Bypass", false));

    // Crossovers
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID ("xoLow", 1), "Low/Mid XO",
        juce::NormalisableRange<float> (60.0f, 500.0f, 1.0f, 0.5f), 180.0f,
        juce::String(), juce::AudioProcessorParameter::genericParameter,
        [] (float v, int) { return juce::String (static_cast<int> (v)) + " Hz"; }, nullptr));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID ("xoHigh", 1), "Mid/High XO",
        juce::NormalisableRange<float> (500.0f, 10000.0f, 1.0f, 0.5f), 2500.0f,
        juce::String(), juce::AudioProcessorParameter::genericParameter,
        [] (float v, int) { if (v >= 1000.0f) return juce::String (v / 1000.0f, 2) + " kHz"; return juce::String (static_cast<int> (v)) + " Hz"; }, nullptr));

    // Por banda: drive (saturacion), clip (threshold), mix
    auto makeBandParams = [&params] (const juce::String& prefix, const juce::String& niceName)
    {
        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID (prefix + "Drive", 1), niceName + " Drive",
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f,
            juce::String(), juce::AudioProcessorParameter::genericParameter,
            [] (float v, int) { return juce::String (static_cast<int> (v)) + "%"; }, nullptr));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID (prefix + "Clip", 1), niceName + " Clip",
            juce::NormalisableRange<float> (-18.0f, 0.0f, 0.1f), 0.0f,
            juce::String(), juce::AudioProcessorParameter::genericParameter,
            [] (float v, int) { return juce::String (v, 1) + " dB"; }, nullptr));

        params.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID (prefix + "Mix", 1), niceName + " Mix",
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
            juce::String(), juce::AudioProcessorParameter::genericParameter,
            [] (float v, int) { return juce::String (static_cast<int> (v)) + "%"; }, nullptr));
    };

    makeBandParams ("low",  "Low");
    makeBandParams ("mid",  "Mid");
    makeBandParams ("high", "High");

    return { params.begin(), params.end() };
}

//==============================================================================
bool JMBTriadAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainIn  = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();

    if (mainIn != mainOut) return false;
    if (mainIn != juce::AudioChannelSet::mono() && mainIn != juce::AudioChannelSet::stereo())
        return false;

    return true;
}

//==============================================================================
void JMBTriadAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    maxBlockSize = samplesPerBlock;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (samplesPerBlock);
    spec.numChannels = 2;

    splitLowLP.prepare  (spec);
    splitLowHP.prepare  (spec);
    splitHighLP.prepare (spec);
    splitHighHP.prepare (spec);

    splitLowLP.setType  (juce::dsp::LinkwitzRileyFilterType::lowpass);
    splitLowHP.setType  (juce::dsp::LinkwitzRileyFilterType::highpass);
    splitHighLP.setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
    splitHighHP.setType (juce::dsp::LinkwitzRileyFilterType::highpass);

    updateCrossovers();

    lowBuf .setSize (2, samplesPerBlock, false, true, true);
    midBuf .setSize (2, samplesPerBlock, false, true, true);
    highBuf.setSize (2, samplesPerBlock, false, true, true);

    const double smoothSec = 0.03;
    inputGainSmoothed.reset  (sampleRate, smoothSec);
    outputGainSmoothed.reset (sampleRate, smoothSec);
    inputGainSmoothed.setCurrentAndTargetValue (1.0f);
    outputGainSmoothed.setCurrentAndTargetValue (1.0f);

    vuLevelL.store (-100.0f);
    vuLevelR.store (-100.0f);
    peakL.store (0.0f);
    peakR.store (0.0f);
}

void JMBTriadAudioProcessor::releaseResources() {}

void JMBTriadAudioProcessor::updateCrossovers()
{
    const float xoLow  = apvts.getRawParameterValue ("xoLow")->load();
    const float xoHigh = apvts.getRawParameterValue ("xoHigh")->load();
    const float xoLowClamped  = juce::jlimit (60.0f,  500.0f,   xoLow);
    const float xoHighClamped = juce::jlimit (xoLowClamped + 50.0f, 10000.0f, xoHigh);

    splitLowLP.setCutoffFrequency  (xoLowClamped);
    splitLowHP.setCutoffFrequency  (xoLowClamped);
    splitHighLP.setCutoffFrequency (xoHighClamped);
    splitHighHP.setCutoffFrequency (xoHighClamped);
}

//==============================================================================
float JMBTriadAudioProcessor::saturate (float x, float driveAmount) noexcept
{
    // driveAmount: 0.0 .. 1.0
    // Soft clip tanh con compensacion de ganancia para que no suba volumen
    if (driveAmount < 1.0e-4f) return x;

    const float g = 1.0f + driveAmount * 5.0f;
    const float driven = x * g;
    const float saturated = std::tanh (driven);
    // Compensar ganancia pre-drive
    const float makeup = 1.0f / std::sqrt (1.0f + driveAmount * 2.0f);
    return saturated * makeup;
}

float JMBTriadAudioProcessor::hardClipDb (float x, float thresholdDb) noexcept
{
    const float ceiling = juce::Decibels::decibelsToGain (thresholdDb);
    return juce::jlimit (-ceiling, ceiling, x);
}

//==============================================================================
void JMBTriadAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    const int numSamples = buffer.getNumSamples();
    const int numChans  = juce::jmin (2, buffer.getNumChannels());

    const bool bypassed = apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    if (bypassed)
    {
        // Solo actualizar meters en bypass
        for (int ch = 0; ch < numChans; ++ch)
        {
            const float rms = buffer.getRMSLevel (ch, 0, numSamples);
            const float peak = buffer.getMagnitude (ch, 0, numSamples);
            const float dbfs = juce::Decibels::gainToDecibels (rms, -100.0f);
            if (ch == 0) { vuLevelL.store (dbfs); peakL.store (peak); }
            else         { vuLevelR.store (dbfs); peakR.store (peak); }
        }
        return;
    }

    // ----- Parametros -----
    const float inputDb  = apvts.getRawParameterValue ("inputGain")->load();
    const float outputDb = apvts.getRawParameterValue ("outputGain")->load();

    const float lowDrive  = apvts.getRawParameterValue ("lowDrive")->load()  * 0.01f;
    const float midDrive  = apvts.getRawParameterValue ("midDrive")->load()  * 0.01f;
    const float highDrive = apvts.getRawParameterValue ("highDrive")->load() * 0.01f;

    const float lowClipDb  = apvts.getRawParameterValue ("lowClip")->load();
    const float midClipDb  = apvts.getRawParameterValue ("midClip")->load();
    const float highClipDb = apvts.getRawParameterValue ("highClip")->load();

    const float lowMix  = apvts.getRawParameterValue ("lowMix")->load()  * 0.01f;
    const float midMix  = apvts.getRawParameterValue ("midMix")->load()  * 0.01f;
    const float highMix = apvts.getRawParameterValue ("highMix")->load() * 0.01f;

    inputGainSmoothed.setTargetValue  (juce::Decibels::decibelsToGain (inputDb));
    outputGainSmoothed.setTargetValue (juce::Decibels::decibelsToGain (outputDb));

    // ----- Actualizar crossovers (si cambiaron) -----
    updateCrossovers();

    // ----- 1) Aplicar input gain -----
    for (int ch = 0; ch < numChans; ++ch)
    {
        auto* data = buffer.getWritePointer (ch);
        for (int n = 0; n < numSamples; ++n)
        {
            data[n] *= inputGainSmoothed.getNextValue();
        }
    }
    // reset smoother para que lo recalcule por sample en la otra pasada? no, dejamos.

    // ----- 2) Split en 3 bandas (LR4) -----
    // Hacemos: input -> (LP -> lowBuf) y (HP -> tempHiBuf)
    // Luego: tempHiBuf -> (LP -> midBuf) y (HP -> highBuf)

    // Copiar input a los 3 buffers
    for (int ch = 0; ch < numChans; ++ch)
    {
        lowBuf.copyFrom  (ch, 0, buffer, ch, 0, numSamples);
        midBuf.copyFrom  (ch, 0, buffer, ch, 0, numSamples);
        highBuf.copyFrom (ch, 0, buffer, ch, 0, numSamples);
    }

    // Procesar lowBuf con LR LowPass (xoLow) -> queda LOW
    {
        juce::dsp::AudioBlock<float> block (lowBuf.getArrayOfWritePointers(),
                                            static_cast<size_t> (numChans),
                                            static_cast<size_t> (numSamples));
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        splitLowLP.process (ctx);
    }

    // Procesar midBuf con LR HighPass (xoLow) y luego LowPass (xoHigh) -> queda MID
    {
        juce::dsp::AudioBlock<float> block (midBuf.getArrayOfWritePointers(),
                                            static_cast<size_t> (numChans),
                                            static_cast<size_t> (numSamples));
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        splitLowHP.process (ctx);
        splitHighLP.process (ctx);
    }

    // Procesar highBuf con LR HighPass (xoLow) y luego HighPass (xoHigh) -> queda HIGH
    {
        juce::dsp::AudioBlock<float> block (highBuf.getArrayOfWritePointers(),
                                            static_cast<size_t> (numChans),
                                            static_cast<size_t> (numSamples));
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        splitLowHP.process (ctx);
        splitHighHP.process (ctx);
    }

    // ----- 3) Procesar cada banda (saturate + clip + mix) -----
    auto processBand = [numChans, numSamples] (juce::AudioBuffer<float>& bandBuf,
                                                float drive, float clipDb, float mix)
    {
        for (int ch = 0; ch < numChans; ++ch)
        {
            auto* data = bandBuf.getWritePointer (ch);
            for (int n = 0; n < numSamples; ++n)
            {
                const float dry = data[n];
                float wet = saturate (dry, drive);
                wet = hardClipDb (wet, clipDb);
                data[n] = dry * (1.0f - mix) + wet * mix;
            }
        }
    };

    processBand (lowBuf,  lowDrive,  lowClipDb,  lowMix);
    processBand (midBuf,  midDrive,  midClipDb,  midMix);
    processBand (highBuf, highDrive, highClipDb, highMix);

    // ----- 4) Sumar las 3 bandas en el buffer original -----
    buffer.clear();
    for (int ch = 0; ch < numChans; ++ch)
    {
        auto* out = buffer.getWritePointer (ch);
        const auto* l = lowBuf.getReadPointer (ch);
        const auto* m = midBuf.getReadPointer (ch);
        const auto* h = highBuf.getReadPointer (ch);
        for (int n = 0; n < numSamples; ++n)
            out[n] = l[n] + m[n] + h[n];
    }

    // ----- 5) Output gain -----
    for (int ch = 0; ch < numChans; ++ch)
    {
        auto* data = buffer.getWritePointer (ch);
        for (int n = 0; n < numSamples; ++n)
            data[n] *= outputGainSmoothed.getNextValue();
    }

    // ----- 6) Metering para el VU (RMS en dBFS + peak) -----
    for (int ch = 0; ch < numChans; ++ch)
    {
        const float rms  = buffer.getRMSLevel (ch, 0, numSamples);
        const float peak = buffer.getMagnitude (ch, 0, numSamples);
        const float dbfs = juce::Decibels::gainToDecibels (rms, -100.0f);
        if (ch == 0) { vuLevelL.store (dbfs); peakL.store (peak); }
        else         { vuLevelR.store (dbfs); peakR.store (peak); }
    }
}

//==============================================================================
juce::AudioProcessorEditor* JMBTriadAudioProcessor::createEditor()
{
    return new JMBTriadAudioProcessorEditor (*this);
}

//==============================================================================
void JMBTriadAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("uiZoom", uiZoom.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void JMBTriadAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xmlState = getXmlFromBinary (data, sizeInBytes))
    {
        if (xmlState->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xmlState);
            if (tree.hasProperty ("uiZoom"))
                uiZoom.store ((float) tree.getProperty ("uiZoom"));
            apvts.replaceState (tree);
        }
    }
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new JMBTriadAudioProcessor();
}
