#pragma once
#include "PluginProcessor.h"

class ConsoleLook final : public juce::LookAndFeel_V4
{
public:
    ConsoleLook();
    void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override;
    void drawButtonText(juce::Graphics&,juce::TextButton&,bool,bool) override;
    void drawButtonBackground(juce::Graphics&,juce::Button&,const juce::Colour&,bool,bool) override;
};

class AnalogHMAutoEQAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit AnalogHMAutoEQAudioProcessorEditor(AnalogHMAutoEQAudioProcessor&);
    ~AnalogHMAutoEQAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    using P = AnalogHMAutoEQAudioProcessor;
    using SA = P::State::SliderAttachment;
    using BA = P::State::ButtonAttachment;
    using CA = P::State::ComboBoxAttachment;
    struct Dial { juce::Slider knob; juce::Label caption; std::unique_ptr<SA> link; };
    P& p;
    ConsoleLook look;
    juce::Component surface;
    juce::TooltipWindow tips {this,650};
    std::array<Dial,15> dials;
    std::array<juce::TextButton,4> bandOn;
    juce::TextButton bypass,autoApply,set,reset,listen,learn,mode,eq,loBell,hiBell,hp,lp,match,undo,redo,bankA,bankB,copy,prev,next,help;
    juce::ComboBox profile,style,presets,zoom;
    std::vector<std::unique_ptr<BA>> toggles;
    std::unique_ptr<CA> profileLink,styleLink;
    juce::Label title,status;
    juce::File presetDirectory;
    juce::Array<juce::File> userPresets;
    int lastPreset=1;
    bool wasLegacy=false, guides=true;
    juce::ValueTree lastPresetState;
    ahm::Bands suggested=ahm::flatBands();
    bool available=false;
    void timerCallback() override;
    void attachTrims();
    void showHelpMenu();
    void refreshPresets();
    void choosePreset();
    void savePreset();
    void loadPreset(int);
    void drawGraph(juce::Graphics&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AnalogHMAutoEQAudioProcessorEditor)
};
