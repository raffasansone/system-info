/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
UsefulVisualizerAudioProcessor::UsefulVisualizerAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       )
#endif
{
}

UsefulVisualizerAudioProcessor::~UsefulVisualizerAudioProcessor()
{
}

//==============================================================================
const juce::String UsefulVisualizerAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool UsefulVisualizerAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool UsefulVisualizerAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool UsefulVisualizerAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double UsefulVisualizerAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int UsefulVisualizerAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int UsefulVisualizerAudioProcessor::getCurrentProgram()
{
    return 0;
}

void UsefulVisualizerAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String UsefulVisualizerAudioProcessor::getProgramName (int index)
{
    return {};
}

void UsefulVisualizerAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void UsefulVisualizerAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // Use this method as the place to do any pre-playback
    // initialisation that you need..
}

void UsefulVisualizerAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool UsefulVisualizerAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void UsefulVisualizerAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    const int numSamples = buffer.getNumSamples();

    const auto* channelDataL = buffer.getReadPointer (/*channel*/ 0);
    const auto* channelDataR = buffer.getNumChannels() == 1 ? channelDataL : buffer.getReadPointer (/*channel*/ 1);

    // Copy entire audio buffer to queue
    pushScopeSamples(channelDataL, channelDataR, numSamples);
    
    for (int i = 0; i < numSamples; ++i) 
    {
        fftBuffer[fftIndex++] = (channelDataL[i] + channelDataR[i]) * 2.f;

        // Send buffer every fftSize samples (might differ from host buffer size)
        if (fftIndex == fftSize)
        {
            window.multiplyWithWindowingTable(fftBuffer.data(), fftSize);
            fft.performFrequencyOnlyForwardTransform(fftBuffer.data());

            // Preparing to pass fft between threads atomically
            std::copy(fftBuffer.begin(), 
                fftBuffer.begin() + fftBins, 
                publishedSpectrum.begin());

            spectrumReady.store(true, std::memory_order_release);
            fftIndex = 0;
        }
    }
}

//==============================================================================
bool UsefulVisualizerAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* UsefulVisualizerAudioProcessor::createEditor()
{
    return new UsefulVisualizerAudioProcessorEditor (*this);
}

//==============================================================================
void UsefulVisualizerAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.
}

void UsefulVisualizerAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory block,
    // whose contents will have been created by the getStateInformation() call.
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new UsefulVisualizerAudioProcessor();
}

void UsefulVisualizerAudioProcessor::pushScopeSamples(const float* left, const float* right, int numSamples) {
    int start1, size1, start2, size2;
    scopeFifo.prepareToWrite(numSamples, start1, size1, start2, size2);

    if (size1 + size2 < numSamples) {
        // We don't care about old samples, reset the whole buffer when it's full
        scopeFifo.reset();
        scopeFifo.prepareToWrite(size1+size2, start1, size1, start2, size2);
    }

    if (size1 > 0)
    {
        juce::FloatVectorOperations::copy(scopeBufferL.data() + start1, left, size1);
        juce::FloatVectorOperations::copy(scopeBufferR.data() + start1, right, size1);
    }

    if (size2 > 0)
    {
        juce::FloatVectorOperations::copy(scopeBufferL.data() + start2, left + size1, size2);
        juce::FloatVectorOperations::copy(scopeBufferR.data() + start2, right + size1, size2);
    }

    scopeFifo.finishedWrite(size1+size2);

}
