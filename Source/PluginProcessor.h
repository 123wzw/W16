#pragma once

#include <JuceHeader.h>
#include "SynthSound.h"
#include "SynthVoice.h"

class SimpleSynthAudioProcessor  : public juce::AudioProcessor
{
public:
    SimpleSynthAudioProcessor();
    ~SimpleSynthAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::Synthesiser& getSynth() { return synth; }

    juce::ADSR::Parameters& getADSRParams() { return adsrParams; }
    void setADSRParams(const juce::ADSR::Parameters& params);

    enum WaveformType { sine, square };
    WaveformType getWaveformType() const { return waveformType; }
    void setWaveformType(WaveformType type);

    void startRecording(const juce::File& file);
    void stopRecording();
    bool isRecording() const { return writer != nullptr; }

    juce::AudioBuffer<float>& getWaveformBuffer() { return waveformBuffer; }
    int getWaveformReadPosition() const { return waveformReadPos; }

private:
    juce::Synthesiser synth;

    juce::ADSR::Parameters adsrParams;
    WaveformType waveformType = sine;

    std::unique_ptr<juce::AudioFormatWriter> writer;
    juce::TimeSliceThread backgroundThread { "Audio Recorder Thread" };

    juce::AudioBuffer<float> waveformBuffer;
    int waveformWritePos = 0;
    int waveformReadPos = 0;

    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SimpleSynthAudioProcessor)
};
