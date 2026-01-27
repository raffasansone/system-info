/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
/**
*/
class UsefulVisualizerAudioProcessorEditor  : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    UsefulVisualizerAudioProcessorEditor (UsefulVisualizerAudioProcessor&);
    ~UsefulVisualizerAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    UsefulVisualizerAudioProcessor& audioProcessor;

    void timerCallback() override;

    // Editor side copy of the FFT
    std::array<float, UsefulVisualizerAudioProcessor::fftBins> spectrum{};

    // Dividing bands
    float lowBand = 0.0f;
    float midBand = 0.0f;
    float highBand = 0.0f;
    // For smooth visual decay
    float lowSmooth = 0.0f;
    float midSmooth = 0.0f;
    float highSmooth = 0.0f;

    double visualizerPhase = 0.0;
    juce::Image trailBuffer;

    juce::Colour THEME_BLACK { juce::uint8(24), juce::uint8(24), juce::uint8(24) };
    juce::Colour THEME_COL1 { juce::uint8(206), juce::uint8(106), juce::uint8(106) };
    juce::Colour THEME_COL2 { juce::uint8(128), juce::uint8(228), juce::uint8(128) };
    juce::Colour THEME_COL3 { juce::uint8(189), juce::uint8(189), juce::uint8(289) };

    std::vector<float*> rawBands{ &lowBand, &midBand, &highBand };
    std::vector<float*> smoothedBands{ &lowSmooth, &midSmooth, &highSmooth };
    std::vector<juce::Colour*> themeColours{ &THEME_COL1, &THEME_COL2, &THEME_COL3 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UsefulVisualizerAudioProcessorEditor)
};
