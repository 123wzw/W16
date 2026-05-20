#include "SynthVoice.h"
#include "SynthSound.h"

SynthVoice::SynthVoice()
{
    adsrParams.attack = 0.1f;
    adsrParams.decay = 0.1f;
    adsrParams.sustain = 0.5f;
    adsrParams.release = 0.4f;
    adsr.setParameters(adsrParams);
}

bool SynthVoice::canPlaySound(juce::SynthesiserSound* sound)
{
    return dynamic_cast<SynthSound*>(sound) != nullptr;
}

void SynthVoice::startNote(int midiNoteNumber, float velocity, juce::SynthesiserSound*, int)
{
    frequency = juce::MidiMessage::getMidiNoteInHertz(midiNoteNumber);
    phaseDelta = frequency / currentSampleRate;
    level = velocity;
    phase = 0.0;
    adsr.reset();
    adsr.noteOn();
}

void SynthVoice::stopNote(float, bool allowTailOff)
{
    if (allowTailOff)
        adsr.noteOff();
    else
        clearCurrentNote();
}

void SynthVoice::renderNextBlock(juce::AudioSampleBuffer& outputBuffer, int startSample, int numSamples)
{
    if (!adsr.isActive())
        return;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        float envelope = adsr.getNextSample();
        float output = getNextSample() * level * envelope;

        for (int channel = 0; channel < outputBuffer.getNumChannels(); ++channel)
        {
            outputBuffer.addSample(channel, startSample + sample, output);
        }

        if (!adsr.isActive())
        {
            clearCurrentNote();
            break;
        }
    }
}

void SynthVoice::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    adsr.setSampleRate(sampleRate);
    juce::ignoreUnused(samplesPerBlock);
}

void SynthVoice::setADSRParams(const juce::ADSR::Parameters& params)
{
    adsrParams = params;
    adsr.setParameters(adsrParams);
}

void SynthVoice::setWaveformType(WaveformType type)
{
    waveformType = type;
}

float SynthVoice::getNextSample()
{
    float sample = 0.0f;

    switch (waveformType)
    {
        case sine:
            sample = std::sin(phase * 2.0 * juce::MathConstants<double>::pi);
            break;
        case square:
            sample = (phase < 0.5) ? 1.0f : -1.0f;
            break;
    }

    phase += phaseDelta;
    if (phase >= 1.0)
        phase -= 1.0;

    return sample * 0.5f;
}
