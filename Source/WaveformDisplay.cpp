#include "WaveformDisplay.h"

WaveformDisplay::WaveformDisplay(SimpleSynthAudioProcessor& p)
    : audioProcessor(p)
{
    startTimerHz(30);
}

WaveformDisplay::~WaveformDisplay()
{
    stopTimer();
}

void WaveformDisplay::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::darkgrey);

    auto bounds = getLocalBounds();
    auto width = bounds.getWidth();
    auto height = bounds.getHeight();
    auto centreY = height / 2;

    g.setColour(juce::Colours::grey);
    g.drawHorizontalLine(centreY, 0, width);

    auto& buffer = audioProcessor.getWaveformBuffer();
    auto bufferSize = buffer.getNumSamples();
    auto readPos = audioProcessor.getWaveformReadPosition();

    if (bufferSize == 0 || width == 0)
        return;

    int samplesToShow = juce::jmin(bufferSize, width * 2);
    int startSample = (readPos - samplesToShow + bufferSize) % bufferSize;

    g.setColour(juce::Colours::lightgreen);

    for (int x = 0; x < width; ++x)
    {
        int sampleIndex = (startSample + (x * samplesToShow) / width) % bufferSize;
        float sample = 0.0f;

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            sample += std::abs(buffer.getSample(ch, sampleIndex));
        }
        sample /= buffer.getNumChannels();

        int barHeight = static_cast<int>(sample * height * 0.9f);
        barHeight = juce::jmax(1, barHeight);

        g.drawVerticalLine(x, centreY - barHeight, centreY + barHeight);
    }

    if (audioProcessor.isRecording())
    {
        g.setColour(juce::Colours::red);
        g.fillEllipse(width - 30, 10, 15, 15);
    }
}

void WaveformDisplay::resized()
{
}

void WaveformDisplay::timerCallback()
{
    repaint();
}
