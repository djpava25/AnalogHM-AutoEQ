#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
const char* ids[] = { "LF", "LMF", "HMF", "HF" };
float value(juce::AudioProcessorValueTreeState& s, const juce::String& id)
{
    if (auto* p = s.getRawParameterValue(id)) return p->load();
    return 0.0f;
}
}
AnalogHMAutoEQAudioProcessor::AnalogHMAutoEQAudioProcessor()
 : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                  .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
   parameters(*this, nullptr, "PARAMETERS", createParameterLayout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout AnalogHMAutoEQAudioProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    p.push_back(std::make_unique<AudioParameterBool>("BYPASS", "EQ Bypass", false));
    p.push_back(std::make_unique<AudioParameterFloat>("HPF", "HPF", NormalisableRange<float>(20.0f, 500.0f, 1.0f, 0.35f), 25.0f, "Hz"));
    p.push_back(std::make_unique<AudioParameterFloat>("LPF", "LPF", NormalisableRange<float>(2000.0f, 20000.0f, 1.0f, 0.45f), 20000.0f, "Hz"));
    p.push_back(std::make_unique<AudioParameterFloat>("OUTPUT", "Output", NormalisableRange<float>(-18.0f, 18.0f, 0.1f), 0.0f, "dB"));
    const float f[4] = { 120.0f, 500.0f, 2500.0f, 9000.0f };
    const float q[4] = { 0.707f, 1.0f, 1.0f, 0.707f };
    for (int i = 0; i < 4; ++i)
    {
        const String id(ids[i]);
        p.push_back(std::make_unique<AudioParameterBool>(id + "_ON", id + " On", true));
        p.push_back(std::make_unique<AudioParameterFloat>(id + "_FREQ", id + " Frequency",
            NormalisableRange<float>(i == 0 ? 30.0f : (i == 1 ? 200.0f : (i == 2 ? 600.0f : 1500.0f)),
                                     i == 0 ? 450.0f : (i == 1 ? 2500.0f : (i == 2 ? 7000.0f : 16000.0f)), 1.0f, 0.35f), f[i], "Hz"));
        p.push_back(std::make_unique<AudioParameterFloat>(id + "_GAIN", id + " Gain",
            NormalisableRange<float>(-15.0f, 15.0f, 0.1f), 0.0f, "dB"));
        if (i == 1 || i == 2)
            p.push_back(std::make_unique<AudioParameterFloat>(id + "_Q", id + " Q",
                NormalisableRange<float>(0.4f, 4.0f, 0.01f, 0.5f), q[i]));
    }
    return { p.begin(), p.end() };
}
void AnalogHMAutoEQAudioProcessor::prepareToPlay(double sr, int)
{
    sampleRateHz = sr;
    for (auto& ch : bands) for (auto& f : ch) f.reset();
    for (auto& f : highPass) f.reset();
    for (auto& f : lowPass) f.reset();
    updateCoefficients();
}
bool AnalogHMAutoEQAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}
void AnalogHMAutoEQAudioProcessor::updateCoefficients()
{
    const auto hp = juce::jlimit(10.0f, (float)(sampleRateHz * 0.40), value(parameters, "HPF"));
    const auto lp = juce::jlimit(100.0f, (float)(sampleRateHz * 0.45), value(parameters, "LPF"));
    auto hpc = juce::dsp::IIR::Coefficients<float>::makeHighPass(sampleRateHz, hp, 0.7071f);
    auto lpc = juce::dsp::IIR::Coefficients<float>::makeLowPass(sampleRateHz, lp, 0.7071f);
    for (auto& f : highPass) f.coefficients = hpc;
    for (auto& f : lowPass) f.coefficients = lpc;
    for (int b = 0; b < 4; ++b)
    {
        const juce::String id(ids[b]);
        const float hz = juce::jlimit(20.0f, (float)(sampleRateHz * 0.45), value(parameters, id + "_FREQ"));
        const float db = value(parameters, id + "_GAIN");
        const float q = (b == 1 || b == 2) ? value(parameters, id + "_Q") : 0.7071f;
        const float linear = juce::Decibels::decibelsToGain(db);
        juce::dsp::IIR::Coefficients<float>::Ptr c;
        if (b == 0) c = juce::dsp::IIR::Coefficients<float>::makeLowShelf(sampleRateHz, hz, q, linear);
        else if (b == 3) c = juce::dsp::IIR::Coefficients<float>::makeHighShelf(sampleRateHz, hz, q, linear);
        else c = juce::dsp::IIR::Coefficients<float>::makePeakFilter(sampleRateHz, hz, q, linear);
        for (auto& ch : bands) ch[(size_t)b].coefficients = c;
    }
}
void AnalogHMAutoEQAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin(2, getTotalNumInputChannels());
    const int n = buffer.getNumSamples();
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch) buffer.clear(ch, 0, n);
    if (value(parameters, "BYPASS") > 0.5f) return;
    updateCoefficients();
    const float out = juce::Decibels::decibelsToGain(value(parameters, "OUTPUT"));
    for (int ch = 0; ch < channels; ++ch)
    {
        auto* x = buffer.getWritePointer(ch);
        for (int i = 0; i < n; ++i)
        {
            float s = highPass[(size_t)ch].processSample(x[i]);
            for (int b = 0; b < 4; ++b)
                if (value(parameters, juce::String(ids[b]) + "_ON") > 0.5f)
                    s = bands[(size_t)ch][(size_t)b].processSample(s);
            s = lowPass[(size_t)ch].processSample(s);
            x[i] = s * out;
        }
    }
}
juce::AudioProcessorEditor* AnalogHMAutoEQAudioProcessor::createEditor() { return new AnalogHMAutoEQAudioProcessorEditor(*this); }
void AnalogHMAutoEQAudioProcessor::getStateInformation(juce::MemoryBlock& d)
{
    auto s = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(s.createXml());
    copyXmlToBinary(*xml, d);
}
void AnalogHMAutoEQAudioProcessor::setStateInformation(const void* d, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(d, size));
    if (xml && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AnalogHMAutoEQAudioProcessor(); }
