#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class AnalogHMAutoEQAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit AnalogHMAutoEQAudioProcessorEditor(AnalogHMAutoEQAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    AnalogHMAutoEQAudioProcessor& processor;
    juce::Label title, subtitle, bandNames[4], hpfLabel, lpfLabel, outputLabel;
    juce::Slider frequency[4], gain[4], q[4], hpf, lpf, output;
    juce::ToggleButton enabled[4];
    juce::ToggleButton bypass { "BYPASS" };
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::array<std::unique_ptr<Attachment>, 15> sliders;
    std::array<std::unique_ptr<ButtonAttachment>, 5> buttons;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AnalogHMAutoEQAudioProcessorEditor)
};
