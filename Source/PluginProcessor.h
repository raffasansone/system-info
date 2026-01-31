/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
*/
class UsefulVisualizerAudioProcessor  : public juce::AudioProcessor
                            #if JucePlugin_Enable_ARA
                             , public juce::AudioProcessorARAExtension
                            #endif
{
public:
    // FFT
    static constexpr int fftOrder = 9;
    static constexpr int fftSize = 1 << fftOrder; // 2^9 = 512 samples
    static constexpr int fftBins = fftSize / 2; // 256 FFT bins
    // Time-domain
    static constexpr int scopeFifoSize = 2048;

    juce::AbstractFifo scopeFifo{ scopeFifoSize };
    std::array<float, scopeFifoSize> scopeBufferL{};
    std::array<float, scopeFifoSize> scopeBufferR{};

    //==============================================================================
    UsefulVisualizerAudioProcessor();
    ~UsefulVisualizerAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    std::array<float, fftBins> publishedSpectrum{};
    std::atomic<bool> spectrumReady{ false };

private:

    juce::dsp::FFT fft{ fftOrder };
    juce::dsp::WindowingFunction<float> window{
        fftSize, juce::dsp::WindowingFunction<float>::hann
    };

    std::array<float, fftSize * 2> fftBuffer{};
    int fftIndex = 0;

    void pushScopeSamples(const float* left, const float* right, int numSamples);

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UsefulVisualizerAudioProcessor)
};
