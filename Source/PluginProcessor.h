#pragma once

#include <JuceHeader.h>
#include <atomic>

//==============================================================================
/**
    JMB TRIAD — Multiband Clipper + Harmonic Saturator (3 bandas)
    v0.1.0

    Flujo DSP:
      Input Gain -> LR4 Split (3 bandas) -> por banda: Saturate + Clip + Mix -> Sum -> Output Gain -> VU
*/
class JMBTriadAudioProcessor : public juce::AudioProcessor
{
public:
    //==============================================================================
    JMBTriadAudioProcessor();
    ~JMBTriadAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    //==============================================================================
    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    //==============================================================================
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    // State publico
    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Para el editor (metering y zoom)
    std::atomic<float> vuLevelL { 0.0f };    // dBFS output canal L
    std::atomic<float> vuLevelR { 0.0f };    // dBFS output canal R
    std::atomic<float> peakL   { 0.0f };    // peak canal L
    std::atomic<float> peakR   { 0.0f };    // peak canal R

    // UI zoom (no es un parametro automable, se guarda con el estado)
    std::atomic<float> uiZoom { 1.0f };

    // Constantes de calibracion
    // Sweet spot: +4 dBu = 0 VU = -18 dBFS (estandar broadcast/pro)
    static constexpr float kZeroVuDbfs = -18.0f;

    double getCurrentSampleRate() const noexcept { return currentSampleRate; }

private:
    //==============================================================================
    using LRFilter = juce::dsp::LinkwitzRileyFilter<float>;

    // Splitters LR4 para separar en 3 bandas
    LRFilter splitLowLP;    // Pasa banda LOW
    LRFilter splitLowHP;    // Deja pasar MID+HIGH
    LRFilter splitHighLP;   // De MID+HIGH -> MID
    LRFilter splitHighHP;   // De MID+HIGH -> HIGH

    // Buffers por banda
    juce::AudioBuffer<float> lowBuf, midBuf, highBuf;

    // Smoothed gains
    juce::LinearSmoothedValue<float> inputGainSmoothed { 1.0f };
    juce::LinearSmoothedValue<float> outputGainSmoothed { 1.0f };

    double currentSampleRate = 44100.0;
    int    maxBlockSize = 512;

    // DSP helpers
    static float saturate (float x, float driveAmount) noexcept;
    static float hardClipDb (float x, float thresholdDb) noexcept;

    void updateCrossovers();

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JMBTriadAudioProcessor)
};
