#include "PluginProcessor.h"
#include "PluginEditor.h"

SimpleSynthAudioProcessorEditor::SimpleSynthAudioProcessorEditor (SimpleSynthAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p), waveformDisplay(p)
{
    setSize (500, 550);

    waveformLabel.setText("Waveform", juce::dontSendNotification);
    waveformLabel.attachToComponent(&waveformSelector, true);
    addAndMakeVisible(waveformLabel);

    waveformSelector.addItem("Sine", 1);
    waveformSelector.addItem("Square", 2);
    waveformSelector.setSelectedId(1);
    waveformSelector.onChange = [this] {
        auto selected = waveformSelector.getSelectedId();
        audioProcessor.setWaveformType(
            selected == 1 ? SimpleSynthAudioProcessor::sine
                          : SimpleSynthAudioProcessor::square);
    };
    addAndMakeVisible(waveformSelector);

    attackSlider.setRange(0.01f, 2.0f, 0.01f);
    attackSlider.setValue(audioProcessor.getADSRParams().attack);
    attackSlider.setSliderStyle(juce::Slider::Rotary);
    attackSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
    attackSlider.onValueChange = [this] {
        auto params = audioProcessor.getADSRParams();
        params.attack = attackSlider.getValue();
        audioProcessor.setADSRParams(params);
    };
    addAndMakeVisible(attackSlider);

    attackLabel.setText("Attack", juce::dontSendNotification);
    attackLabel.attachToComponent(&attackSlider, false);
    addAndMakeVisible(attackLabel);

    decaySlider.setRange(0.01f, 2.0f, 0.01f);
    decaySlider.setValue(audioProcessor.getADSRParams().decay);
    decaySlider.setSliderStyle(juce::Slider::Rotary);
    decaySlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
    decaySlider.onValueChange = [this] {
        auto params = audioProcessor.getADSRParams();
        params.decay = decaySlider.getValue();
        audioProcessor.setADSRParams(params);
    };
    addAndMakeVisible(decaySlider);

    decayLabel.setText("Decay", juce::dontSendNotification);
    decayLabel.attachToComponent(&decaySlider, false);
    addAndMakeVisible(decayLabel);

    sustainSlider.setRange(0.0f, 1.0f, 0.01f);
    sustainSlider.setValue(audioProcessor.getADSRParams().sustain);
    sustainSlider.setSliderStyle(juce::Slider::Rotary);
    sustainSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
    sustainSlider.onValueChange = [this] {
        auto params = audioProcessor.getADSRParams();
        params.sustain = sustainSlider.getValue();
        audioProcessor.setADSRParams(params);
    };
    addAndMakeVisible(sustainSlider);

    sustainLabel.setText("Sustain", juce::dontSendNotification);
    sustainLabel.attachToComponent(&sustainSlider, false);
    addAndMakeVisible(sustainLabel);

    releaseSlider.setRange(0.01f, 5.0f, 0.01f);
    releaseSlider.setValue(audioProcessor.getADSRParams().release);
    releaseSlider.setSliderStyle(juce::Slider::Rotary);
    releaseSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
    releaseSlider.onValueChange = [this] {
        auto params = audioProcessor.getADSRParams();
        params.release = releaseSlider.getValue();
        audioProcessor.setADSRParams(params);
    };
    addAndMakeVisible(releaseSlider);

    releaseLabel.setText("Release", juce::dontSendNotification);
    releaseLabel.attachToComponent(&releaseSlider, false);
    addAndMakeVisible(releaseLabel);

    recordButton.setButtonText("Record");
    recordButton.onClick = [this] {
        if (! audioProcessor.isRecording())
        {
            auto file = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                .getChildFile("SimpleSynth_Recording.wav");
            audioProcessor.startRecording(file);
            recordButton.setButtonText("Stop");
            recordButton.setColour(juce::TextButton::buttonColourId, juce::Colours::red);
        }
        else
        {
            audioProcessor.stopRecording();
            recordButton.setButtonText("Record");
            recordButton.setColour(juce::TextButton::buttonColourId,
                getLookAndFeel().findColour(juce::TextButton::buttonColourId));
        }
    };
    addAndMakeVisible(recordButton);

    addAndMakeVisible(waveformDisplay);
}

SimpleSynthAudioProcessorEditor::~SimpleSynthAudioProcessorEditor()
{
}

void SimpleSynthAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

    g.setColour (juce::Colours::white);
    g.setFont (20.0f);
    g.drawFittedText ("Simple Synth", getLocalBounds().removeFromTop(50),
                      juce::Justification::centred, 1);
}

void SimpleSynthAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop(60);

    auto waveformArea = area.removeFromTop(60);
    waveformSelector.setBounds(waveformArea.removeFromLeft(200).withSizeKeepingCentre(150, 30));
    recordButton.setBounds(waveformArea.withSizeKeepingCentre(100, 30));

    auto adsrArea = area.removeFromTop(200);
    auto sliderWidth = adsrArea.getWidth() / 4;

    attackSlider.setBounds(adsrArea.removeFromLeft(sliderWidth).withSizeKeepingCentre(100, 120));
    decaySlider.setBounds(adsrArea.removeFromLeft(sliderWidth).withSizeKeepingCentre(100, 120));
    sustainSlider.setBounds(adsrArea.removeFromLeft(sliderWidth).withSizeKeepingCentre(100, 120));
    releaseSlider.setBounds(adsrArea.withSizeKeepingCentre(100, 120));

    waveformDisplay.setBounds(area.reduced(10));
}
