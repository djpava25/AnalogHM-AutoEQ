#pragma once
#include <JuceHeader.h>
#include "Analysis.h"

class AnalogHMAutoEQAudioProcessor final : public juce::AudioProcessor, private juce::Timer
{
public:
    using State = juce::AudioProcessorValueTreeState;
    AnalogHMAutoEQAudioProcessor();
    ~AnalogHMAutoEQAudioProcessor() override { stopTimer(); }
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "AnalogHM AutoEQ"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;
    static State::ParameterLayout createParameterLayout();

    juce::UndoManager history;
    State parameters;
    ahm::Settings settings() const;
    ahm::Bands recommendation() const;
    bool hasCapture() const;
    void learn(bool start);
    void applySuggestion();
    void resetEQ();
    void setValue(const juce::String&,float);
    void selectSlot(int);
    void copySlot();
    int slot() const { return activeSlot.load(); }
    juce::ValueTree snapshot();
    void restore(const juce::ValueTree&);
    void factory(int index);
    static const juce::StringArray profiles, styles;
    std::atomic<float> progress {-1}, inputPeak {0}, outputPeak {0};
    std::array<std::atomic<float>,ahm::bins> spectrum {};
    std::atomic<bool> audition {false}, displayActive {false}, legacy {false};
    std::atomic<double> rate {48000};
private:
    using Raw = std::atomic<float>*;
    struct BandPointers { Raw hz, db, q, on, bell; };
    std::array<BandPointers,4> bandParams {};
    Raw bypass, hp, lp, output, oldHp, oldLp, oldOut, input, intensity, black, eq, hpOn, lpOn, match;
    Raw profile, style, automatic;
    ahm::Analyser analyser;
    ahm::Engine engine;
    std::atomic<unsigned> request {0};
    unsigned seenRequest = 0, readyRequest = 0, deliveredRequest = 0;
    ahm::Capture pending, mailbox;
    juce::SpinLock mailLock, previewLock;
    ahm::Bands preview = ahm::flatBands(), audioPreview = ahm::flatBands();
    mutable juce::CriticalSection stateLock;
    ahm::Capture learned;
    int lastProfile = -1, lastStyle = -1, lastMode = -1;
    bool lastAuto = false;
    std::atomic<int> activeSlot {0};
    juce::ValueTree slots[2];
    void timerCallback() override;
    void writeBands(const ahm::Bands&);
    void updateRecommendation(bool apply);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AnalogHMAutoEQAudioProcessor)
};
