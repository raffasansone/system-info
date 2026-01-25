/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <chrono>

//#if JUCE_WINDOWS
// #include "Windows.h"
// #include "processthreadsapi.h"
//#endif

//==============================================================================
UsefulVisualizerAudioProcessorEditor::UsefulVisualizerAudioProcessorEditor (UsefulVisualizerAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Make sure that before the constructor has finished, you've set the
    // editor's size to whatever you need it to be.
    setSize (700, 400);
    
    startTimerHz(30);
}

UsefulVisualizerAudioProcessorEditor::~UsefulVisualizerAudioProcessorEditor()
{
}

//==============================================================================
void UsefulVisualizerAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (THEME_BLACK);

    auto area = getLocalBounds().reduced(42);
    int bandwidth = area.getWidth() / 5;

    auto smooth = [](float input, float& state)
        {
            // The smaller, the slower
            static constexpr float attack = 0.5f;
            static constexpr float release = 0.08f;

            if (input > state)
                state += attack * (input - state);
            else
                state += release * (input - state);
        };

    smooth(lowBand, lowSmooth);
    smooth(midBand, midSmooth);
    smooth(highBand, highSmooth);

    auto drawBand = [&](int index, float value, juce::Colour colour)
        {
            auto band = area.withWidth(bandwidth)
                .withX(area.getX() + index * bandwidth);

            float h = juce::jlimit(0.0f, 1.0f, value * 0.001f)
                * band.getHeight();

            g.setColour(colour);
            g.fillRect(band.removeFromBottom((int)h));
        };

    // Skip band slot 0 to center the visualizer
    drawBand(1, lowSmooth, THEME_COL1);
    drawBand(2, midSmooth, THEME_COL2);
    drawBand(3, highSmooth, THEME_COL3);

    g.setColour (juce::Colours::white); 

    // Clock
    g.setFont (26.0f);
    auto time_now = std::chrono::system_clock::now();
    std::time_t time_t_now = std::chrono::system_clock::to_time_t(time_now);
    g.drawFittedText(juce::String(std::ctime(&time_t_now)), getLocalBounds().reduced(10), juce::Justification::bottomRight, 1);

//#if JUCE_WINDOWS
//
//    g.setFont(12.0f);
//
//    FILETIME lpIdleTime;
//    FILETIME lpKernelTime;
//    FILETIME lpUserTime;
//
//    ::GetSystemTimes(
//        &lpIdleTime,
//        &lpKernelTime,
//        &lpUserTime
//    );
//    
//    DWORD test = lpKernelTime.dwLowDateTime;
//    g.drawFittedText (juce::String(test), getLocalBounds().reduced(34), juce::Justification::bottomRight, 1);
//#endif

}

void UsefulVisualizerAudioProcessorEditor::resized()
{
    // This is generally where you'll want to lay out the positions of any
    // subcomponents in your editor..
}

void UsefulVisualizerAudioProcessorEditor::timerCallback()
{
    // Exchange will get back the old value, which is true only 
    // if processor computation is ready, and sets it back to false.
    if (audioProcessor.spectrumReady.exchange(false, std::memory_order_acquire))
    {
        spectrum = audioProcessor.publishedSpectrum;

        lowBand = midBand = highBand = 0.0f;

        const double sr = audioProcessor.getSampleRate();
        const double hzPerBin = sr / UsefulVisualizerAudioProcessor::fftSize;

        for (int bin = 1; bin < spectrum.size(); ++bin)
        {
            float freq = float(bin * hzPerBin);
            float v = spectrum[bin];

            if (freq < 500.f)    lowBand += v;
            if (freq < 1000.f)   midBand += v;
            else                highBand += v;
        }
    }

    repaint();
}
