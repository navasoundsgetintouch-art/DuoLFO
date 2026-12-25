#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class DuoLFOAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit DuoLFOAudioProcessorEditor(DuoLFOAudioProcessor&);
    ~DuoLFOAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    class LFOCard final : public juce::Component
    {
    public:
        LFOCard(DuoLFOAudioProcessor&, juce::String heading, juce::Colour accent,
                juce::String rateID, juce::String amountID, juce::String phaseID,
                juce::String waveID, juce::String amountLabel);
        void paint(juce::Graphics&) override;
        void resized() override;
    private:
        juce::AudioProcessorValueTreeState& state;
        juce::Colour tint;
        juce::String heading;
        juce::Label title, rateLabel, amountLabel, phaseLabel;
        juce::Slider rate, amount, phase;
        juce::ComboBox wave;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rateAttach, amountAttach, phaseAttach;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveAttach;
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LFOCard)
    };

    DuoLFOAudioProcessor& processor;
    LFOCard mainLfo, rateLfo;
    juce::Label brand, subtitle, outputTitle, ccLabel, channelLabel;
    juce::Slider ccNumber, midiChannel;
    juce::TextButton testLoopButton { "PLAY TEST LOOP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ccAttach, channelAttach;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DuoLFOAudioProcessorEditor)
};

