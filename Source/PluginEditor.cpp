/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <chrono>

//==============================================================================
UsefulVisualizerAudioProcessorEditor::UsefulVisualizerAudioProcessorEditor (UsefulVisualizerAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Make sure that before the constructor has finished, you've set the
    // editor's size to whatever you need it to be.
    setSize (700, 400);
    
    startTimerHz(25);
}

UsefulVisualizerAudioProcessorEditor::~UsefulVisualizerAudioProcessorEditor()
{
}

void UsefulVisualizerAudioProcessorEditor::mouseDown(const juce::MouseEvent&)
{
    int next = (static_cast<int>(currentMode) + 1)
        % static_cast<int>(VisualizerType::NumModes);

    currentMode = static_cast<VisualizerType>(next);
    repaint();
}


// VIS 1
void UsefulVisualizerAudioProcessorEditor::drawBands (juce::Graphics& g)
{
    //g.fillAll (THEME_BLACK);
    auto area = getLocalBounds().reduced(42);
    int bandwidth = area.getWidth() / 7;

    auto drawBand = [&area, &bandwidth](int index, float value, juce::Colour colour, juce::Graphics& gr)
        {
            auto band = area.withWidth(bandwidth)
                .withX(area.getX() + index * bandwidth);

            float h = juce::jlimit(0.0f, 1.0f, value * 0.001f)
                * band.getHeight();

            gr.setColour(colour);
            gr.fillRect(band.removeFromBottom((int)h).removeFromLeft((int)bandwidth * 0.9).removeFromRight((int)bandwidth * 0.9));
        };

    //// Skip band slot 0 to center the visualizer
    drawBand(1, lowSmooth, THEME_COL1, g);
    drawBand(2, (lowSmooth + midSmooth) * 0.5f, THEME_COL2, g);
    drawBand(3, midSmooth, THEME_COL3, g);
    drawBand(4, (midSmooth + highSmooth) * 0.3f, THEME_COL2, g);
    drawBand(5, highSmooth * 0.3f, THEME_COL1, g);
}


// VIS 2
void UsefulVisualizerAudioProcessorEditor::drawCubes(juce::Graphics& g)
{
    juce::Graphics tg(trailBuffer);

    static float deg_120 = juce::MathConstants<float>::twoPi / 3.0f;

    // Fade previous frame
    tg.setColour(juce::Colours::black.withAlpha(0.1f));
    tg.fillRect(trailBuffer.getBounds());

    // New frame
    auto centre = trailBuffer.getBounds().getCentre().toFloat();
    float baseRadius = 0.0f;

    for (int i = 0; i < 3; ++i)
    {
        float magnitude = *smoothedBands.at(i) / 800.f; // already smoothed
        float angle = (float)visualizerPhase + i * deg_120;
        float sinAngle = sin(angle);
        float cosAngle = cos(angle);

        float radius = baseRadius + magnitude * 120.0f;

        juce::Point<float> p
        {
            centre.x + cosAngle * radius,
            centre.y + sinAngle * radius
        };

        tg.setColour((*themeColours.at(i)));

        tg.fillRect(
            p.x - (radius / 2.f),
            p.y - (radius / 2.f),
            radius,
            radius);
    }

    for (int i = 0; i < 64; ++i)
    {
        float t = i / 64.0f;
        float angle = t * juce::MathConstants<float>::twoPi + visualizerPhase * 0.5f;
        float sinAngle = sin(angle);
        float cosAngle = cos(angle);

        float energy =
            *smoothedBands.at(0) * std::abs(sinAngle) +
            *smoothedBands.at(1) * std::abs(std::cos(angle * 1.3f)) +
            *smoothedBands.at(2) * std::abs(std::sin(angle * 0.7f));

        float len = 40.0f + energy / 2.5f;

        juce::Point<float> p1 = centre;
        juce::Point<float> p2
        {
            centre.x + cosAngle * len,
            centre.y + sinAngle * len
        };

        g.setColour(juce::Colours::grey.withAlpha(0.8f));
        g.drawLine({ p1, p2 }, 1.0f);
    }

    float hue = std::fmod(visualizerPhase * 0.05f, 1.0f);
    g.setColour(juce::Colour::fromHSV(hue, 1.f, 1.f, 0.5f));
    g.fillRect(trailBuffer.getBounds());

    g.drawImageAt(trailBuffer, 0, 0);
}


// VIS 3
void UsefulVisualizerAudioProcessorEditor::drawOscilloscope(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);

    currentFrame = (currentFrame + 1) % numTrailFrames;

    // Clear the frame we’re about to reuse
    trailFrames[currentFrame].clear(trailFrames[currentFrame].getBounds(),
        juce::Colours::transparentBlack);

    // Shrink frame
    juce::Graphics tg(trailFrames[currentFrame]);
    tg.addTransform(juce::AffineTransform::scale(scaleTransform));

    auto centre = getLocalBounds().getCentre().toFloat();

    float hue = std::fmod(visualizerPhase * 0.05f, 1.0f);

    // Paint calculated vectorscope
    float magnitude = *smoothedBands.at(1) / 500.f;
    tg.setColour(juce::Colour::fromHSV(hue, 1.f, 1.f, 0.5f));
    tg.strokePath(scopePath, juce::PathStrokeType(1.0f * magnitude));

    for (int i = 0; i < numTrailFrames; ++i)
    {
        int index = (currentFrame - i + numTrailFrames) % numTrailFrames;

        g.setOpacity(framesFade[index]);

        float scale = 1.0f + index * 0.008f;

        // subtle outward growth
        juce::AffineTransform t =
            juce::AffineTransform::translation(-centre.x, -centre.y)
            .scaled(scale, scale)
            .translated(centre.x, centre.y);

        // Upsample (rendered at half resolution)
        juce::RectanglePlacement placement(juce::RectanglePlacement::stretchToFit);

        t = t.followedBy(placement.getTransformToFit(trailFrames[index].getBounds().toFloat(),
            getLocalBounds().toFloat()));
        g.drawImageTransformed(trailFrames[index], t, false);
    }

    g.setOpacity(1.0f);
}


//==============================================================================
void UsefulVisualizerAudioProcessorEditor::paint (juce::Graphics& g)
{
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

    switch (currentMode)
    {
    case VisualizerType::Bands :
        drawBands(g);
        break;
    case VisualizerType::Cubes :
        drawCubes(g);
        break;
    case VisualizerType::Goniometer :
        drawOscilloscope(g);
        break;
    default: break;
    }

    // Clock
    juce::Font font(40.f);
    font = font.boldened();
    font.setExtraKerningFactor(0.03f);
    
    g.setColour (juce::Colours::white); 
    g.setFont (font);

    auto time_now = std::chrono::system_clock::now();
    std::time_t time_t_now = std::chrono::system_clock::to_time_t(time_now);
    g.drawFittedText(juce::String(std::ctime(&time_t_now)), getLocalBounds().reduced(6), juce::Justification::bottomRight, 1);
}

void UsefulVisualizerAudioProcessorEditor::resized()
{
    trailBuffer = juce::Image(juce::Image::ARGB,
        getWidth(),
        getHeight(),
        true);

    for (auto& img : trailFrames)
        img = juce::Image(juce::Image::ARGB, getWidth() * scaleTransform, getHeight() * scaleTransform, true);
}

void UsefulVisualizerAudioProcessorEditor::timerCallback()
{
    // Time domain
    updateScopePath();
    
    // FFT:
    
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

    visualizerPhase += 0.03;

    repaint();
}

void UsefulVisualizerAudioProcessorEditor::updateScopePath()
{
    auto& proc = audioProcessor; // your processor reference

    int available = proc.scopeFifo.getNumReady();

    if (available == 0)
        return;

    scopeL.resize(available);
    scopeR.resize(available);

    int start1, size1, start2, size2;
    proc.scopeFifo.prepareToRead(available, start1, size1, start2, size2);

    if (size1 > 0)
    {
        std::copy_n(proc.scopeBufferL.data() + start1, size1, scopeL.data());
        std::copy_n(proc.scopeBufferR.data() + start1, size1, scopeR.data());
    }

    if (size2 > 0)
    {
        std::copy_n(proc.scopeBufferL.data() + start2, size2, scopeL.data() + size1);
        std::copy_n(proc.scopeBufferR.data() + start2, size2, scopeR.data() + size1);
    }

    proc.scopeFifo.finishedRead(size1 + size2);

    buildPath(scopeL, scopeR);
}

void UsefulVisualizerAudioProcessorEditor::buildPath(const std::vector<float>& L,
    const std::vector<float>& R)
{
    auto area = getLocalBounds().toFloat();
    auto centre = area.getCentre();
    float scale = std::min(area.getWidth(), area.getHeight()) * 0.85f;

    scopePath.clear();

    for (size_t i = 0; i < L.size(); ++i)
    {
        float x = (L[i] + R[i]) * 0.5f;  // mid
        float y = (L[i] - R[i]) * 0.8f;  // side

        float px = centre.x + x * scale;
        float py = centre.y - y * scale;

        if (i == 0)
            scopePath.startNewSubPath(px, py);
        else
            scopePath.lineTo(px, py);
    }
}