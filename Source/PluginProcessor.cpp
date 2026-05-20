#include "PluginProcessor.h"
#include "PluginEditor.h"

static const int waveformBufferSize = 44100 * 2;

SimpleSynthAudioProcessor::SimpleSynthAudioProcessor()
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
    for (int i = 0; i < 8; ++i)
        synth.addVoice(new SynthVoice());

    synth.addSound(new SynthSound());

    adsrParams.attack = 0.1f;
    adsrParams.decay = 0.1f;
    adsrParams.sustain = 0.5f;
    adsrParams.release = 0.4f;

    waveformBuffer.setSize(2, waveformBufferSize);
    waveformBuffer.clear();
    backgroundThread.startThread();
}

SimpleSynthAudioProcessor::~SimpleSynthAudioProcessor()
{
    stopRecording();
    backgroundThread.stopThread(1000);
}

const juce::String SimpleSynthAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool SimpleSynthAudioProcessor::acceptsMidi() const
{
    return true;
}

bool SimpleSynthAudioProcessor::producesMidi() const
{
    return false;
}

bool SimpleSynthAudioProcessor::isMidiEffect() const
{
    return false;
}

double SimpleSynthAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int SimpleSynthAudioProcessor::getNumPrograms()
{
    return 1;
}

int SimpleSynthAudioProcessor::getCurrentProgram()
{
    return 0;
}

void SimpleSynthAudioProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused (index);
}

const juce::String SimpleSynthAudioProcessor::getProgramName (int index)
{
    juce::ignoreUnused (index);
    return {};
}

void SimpleSynthAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

void SimpleSynthAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    synth.setCurrentPlaybackSampleRate(sampleRate);

    for (int i = 0; i < synth.getNumVoices(); ++i)
    {
        if (auto* voice = dynamic_cast<SynthVoice*>(synth.getVoice(i)))
        {
            voice->prepareToPlay(sampleRate, samplesPerBlock);
        }
    }
}

void SimpleSynthAudioProcessor::releaseResources()
{
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool SimpleSynthAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    #if ! JucePlugin_IsSynth
     if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
         return false;
    #endif

    return true;
  #endif
}
#endif

void SimpleSynthAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    synth.renderNextBlock(buffer, midiMessages, 0, buffer.getNumSamples());

    if (writer != nullptr)
    {
        writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());
    }

    auto numChannels = buffer.getNumChannels();
    auto numSamples = buffer.getNumSamples();

    for (int ch = 0; ch < numChannels && ch < waveformBuffer.getNumChannels(); ++ch)
    {
        auto* src = buffer.getReadPointer(ch);
        auto* dst = waveformBuffer.getWritePointer(ch);

        for (int i = 0; i < numSamples; ++i)
        {
            dst[(waveformWritePos + i) % waveformBufferSize] = src[i];
        }
    }

    waveformWritePos = (waveformWritePos + numSamples) % waveformBufferSize;
    waveformReadPos = waveformWritePos;
}

bool SimpleSynthAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* SimpleSynthAudioProcessor::createEditor()
{
    return new SimpleSynthAudioProcessorEditor (*this);
}

void SimpleSynthAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::MemoryOutputStream stream(destData, false);
    stream.writeFloat(adsrParams.attack);
    stream.writeFloat(adsrParams.decay);
    stream.writeFloat(adsrParams.sustain);
    stream.writeFloat(adsrParams.release);
    stream.writeInt(static_cast<int>(waveformType));
}

void SimpleSynthAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    juce::MemoryInputStream stream(data, static_cast<size_t>(sizeInBytes), false);
    adsrParams.attack = stream.readFloat();
    adsrParams.decay = stream.readFloat();
    adsrParams.sustain = stream.readFloat();
    adsrParams.release = stream.readFloat();
    waveformType = static_cast<WaveformType>(stream.readInt());
    setADSRParams(adsrParams);
}

void SimpleSynthAudioProcessor::setADSRParams(const juce::ADSR::Parameters& params)
{
    adsrParams = params;
    for (int i = 0; i < synth.getNumVoices(); ++i)
    {
        if (auto* voice = dynamic_cast<SynthVoice*>(synth.getVoice(i)))
        {
            voice->setADSRParams(params);
        }
    }
}

void SimpleSynthAudioProcessor::setWaveformType(WaveformType type)
{
    waveformType = type;
    for (int i = 0; i < synth.getNumVoices(); ++i)
    {
        if (auto* voice = dynamic_cast<SynthVoice*>(synth.getVoice(i)))
        {
            voice->setWaveformType(static_cast<SynthVoice::WaveformType>(type));
        }
    }
}

void SimpleSynthAudioProcessor::startRecording(const juce::File& file)
{
    stopRecording();

    juce::WavAudioFormat wavFormat;
    std::unique_ptr<juce::FileOutputStream> stream(new juce::FileOutputStream(file));

    if (stream->openedOk())
    {
        writer.reset(wavFormat.createWriterFor(stream.release(),
                                                currentSampleRate,
                                                2,
                                                16,
                                                {},
                                                0));
    }
}

void SimpleSynthAudioProcessor::stopRecording()
{
    writer.reset();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SimpleSynthAudioProcessor();
}
