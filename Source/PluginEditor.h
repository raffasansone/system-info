/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

enum class VisualizerType
{
    Bands,
    Cubes,
    Goniometer,
    NumModes
};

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
    void mouseDown(const juce::MouseEvent&) override;

private:
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    UsefulVisualizerAudioProcessor& audioProcessor;

    void timerCallback() override;
    void updateScopePath();
    void buildPath(const std::vector<float>& L, const std::vector<float>& R);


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

    // Editor side copy of time domain samples
    juce::Path scopePath;
    std::vector<float> scopeL, scopeR;

    double visualizerPhase = 0.0;
    juce::Image trailBuffer; // continuously fading buffer

    static constexpr int numTrailFrames = 3;
    static constexpr float framesFade[numTrailFrames] = { 1.0f, 0.5f, 0.2f };
    //static constexpr int numTrailFrames = 1;
    //static constexpr float framesFade[numTrailFrames] = { 1.0f };
    std::array<juce::Image, numTrailFrames> trailFrames; // finite persistance buffer
    int currentFrame = 0;
    float scaleTransform = 0.25f;

    juce::Colour THEME_COL1 { juce::uint8(206), juce::uint8(106), juce::uint8(106) };
    juce::Colour THEME_COL2 { juce::uint8(128), juce::uint8(228), juce::uint8(128) };
    juce::Colour THEME_COL3 { juce::uint8(189), juce::uint8(189), juce::uint8(289) };

    std::vector<float*> rawBands{ &lowBand, &midBand, &highBand };
    std::vector<float*> smoothedBands{ &lowSmooth, &midSmooth, &highSmooth };
    std::vector<juce::Colour*> themeColours{ &THEME_COL1, &THEME_COL2, &THEME_COL3 };

    void drawBands(juce::Graphics& g);
    void drawCubes(juce::Graphics& g);
    void drawOscilloscope(juce::Graphics& g);

    VisualizerType currentMode{ VisualizerType::Bands };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UsefulVisualizerAudioProcessorEditor)
};
