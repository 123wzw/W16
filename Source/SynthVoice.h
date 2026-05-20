#pragma once

#include <JuceHeader.h>

class SynthVoice : public juce::SynthesiserVoice
{
public:
    enum WaveformType { sine, square };

    SynthVoice();

    bool canPlaySound(juce::SynthesiserSound* sound) override;
    void startNote(int midiNoteNumber, float velocity, juce::SynthesiserSound*, int) override;
    void stopNote(float, bool allowTailOff) override;
    void pitchWheelMoved(int) override {}
    void controllerMoved(int, int) override {}
    void renderNextBlock(juce::AudioSampleBuffer& outputBuffer, int startSample, int numSamples) override;

    void prepareToPlay(double sampleRate, int samplesPerBlock);
    void setADSRParams(const juce::ADSR::Parameters& params);
    void setWaveformType(WaveformType type);

private:
    float getNextSample();

    juce::ADSR adsr;
    juce::ADSR::Parameters adsrParams;

    WaveformType waveformType = sine;

    double currentSampleRate = 44100.0;
    double frequency = 440.0;
    double phase = 0.0;
    double phaseDelta = 0.0;

    float level = 0.0;

    JUCE_LEAK_DETECTOR(SynthVoice)
};
