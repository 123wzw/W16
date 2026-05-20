#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class WaveformDisplay  : public juce::Component,
                         private juce::Timer
{
public:
    WaveformDisplay(SimpleSynthAudioProcessor&);
    ~WaveformDisplay() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    SimpleSynthAudioProcessor& audioProcessor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveformDisplay)
};
