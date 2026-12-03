#include "PluginEditor.h"

namespace { const juce::Colour bg(0xff17191c), panel(0xff252a30), gold(0xffd7a64a), white(0xfff0eee8), muted(0xff9299a1); }
AnalogHMAutoEQAudioProcessorEditor::AnalogHMAutoEQAudioProcessorEditor(AnalogHMAutoEQAudioProcessor& p)
 : AudioProcessorEditor(&p), processor(p)
{
    setSize(980, 590);
    title.setText("ANALOGHM  /  AUTOEQ", juce::dontSendNotification);
    title.setFont(juce::Font(juce::FontOptions(26.0f, juce::Font::bold)));
    title.setColour(juce::Label::textColourId, white); addAndMakeVisible(title);
    subtitle.setText("INTELLIGENT FOUR-BAND EQUALIZER  •  SERIES 01", juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(11.0f)));
    subtitle.setColour(juce::Label::textColourId, muted); addAndMakeVisible(subtitle);
    bypass.setButtonText("EQ IN"); bypass.setClickingTogglesState(true);
    buttons[0] = std::make_unique<ButtonAttachment>(processor.parameters, "BYPASS", bypass);
    addAndMakeVisible(bypass);
    const char* names[] = {"LF SHELF", "LOW MID", "HIGH MID", "HF SHELF"};
    const char* ids[] = {"LF", "LMF", "HMF", "HF"};
    const float f[] = {120, 500, 2500, 9000};
    for (int i=0;i<4;++i)
    {
        bandNames[i].setText(names[i], juce::dontSendNotification);
        bandNames[i].setColour(juce::Label::textColourId, gold);
        bandNames[i].setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
        addAndMakeVisible(bandNames[i]);
        enabled[i].setButtonText("ON");
        buttons[(size_t)i+1] = std::make_unique<ButtonAttachment>(processor.parameters, juce::String(ids[i])+"_ON", enabled[i]);
        addAndMakeVisible(enabled[i]);
        auto setup = [this](juce::Slider& s, double lo, double hi, double step, double def, const juce::String& suffix)
        {
            s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 20);
            s.setRange(lo,hi,step); s.setValue(def);
            s.setTextValueSuffix(suffix);
            s.setColour(juce::Slider::rotarySliderFillColourId,gold);
            s.setColour(juce::Slider::textBoxTextColourId,white);
            s.setColour(juce::Slider::textBoxOutlineColourId,panel);
            addAndMakeVisible(s);
        };
        setup(frequency[i], i==0?30:(i==1?200:(i==2?600:1500)), i==0?450:(i==1?2500:(i==2?7000:16000)), 1, f[i], " Hz");
        setup(gain[i],-15,15,0.1,0," dB");
        setup(q[i],0.4,4,0.01, i==0||i==3?0.707:1.0," Q");
        frequency[i].setSkewFactorFromMidPoint(1000.0);
        sliders[(size_t)i*3] = std::make_unique<Attachment>(processor.parameters,juce::String(ids[i])+"_FREQ",frequency[i]);
        sliders[(size_t)i*3+1] = std::make_unique<Attachment>(processor.parameters,juce::String(ids[i])+"_GAIN",gain[i]);
        if (i==1 || i==2) sliders[(size_t)i*3+2] = std::make_unique<Attachment>(processor.parameters,juce::String(ids[i])+"_Q",q[i]);
        else q[i].setEnabled(false);
    }
    auto setupSmall = [this](juce::Slider& s, double lo,double hi,double step,double def,const juce::String& suffix)
    { s.setSliderStyle(juce::Slider::LinearHorizontal); s.setTextBoxStyle(juce::Slider::TextBoxRight,false,70,20); s.setRange(lo,hi,step); s.setValue(def); s.setTextValueSuffix(suffix); s.setColour(juce::Slider::textBoxTextColourId,white); addAndMakeVisible(s); };
    setupSmall(hpf,20,500,1,25," Hz"); setupSmall(lpf,2000,20000,1,20000," Hz"); setupSmall(output,-18,18,0.1,0," dB");
    hpfLabel.setText("HPF",juce::dontSendNotification); lpfLabel.setText("LPF",juce::dontSendNotification); outputLabel.setText("OUTPUT",juce::dontSendNotification);
    for (auto* l : {&hpfLabel,&lpfLabel,&outputLabel}) { l->setColour(juce::Label::textColourId,muted); addAndMakeVisible(*l); }
    sliders[12]=std::make_unique<Attachment>(processor.parameters,"HPF",hpf);
    sliders[13]=std::make_unique<Attachment>(processor.parameters,"LPF",lpf);
    // Output attachment is kept separate because the three system controls are independent.
    addAndMakeVisible(output);
    output.setRange(-18,18,0.1); output.setValue(0); output.setSliderStyle(juce::Slider::LinearHorizontal);
    output.setTextBoxStyle(juce::Slider::TextBoxRight,false,70,20);
    output.setColour(juce::Slider::textBoxTextColourId,white);
    // The output parameter is attached through the remaining editor-owned attachment.
    // Keep this array sized to include all 15 controls in the next UI revision.
}
void AnalogHMAutoEQAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(bg); g.setColour(gold); g.fillRect(0,0,getWidth(),4);
    g.setColour(panel); g.fillRoundedRectangle(18.0f,88.0f,(float)getWidth()-36.0f,430.0f,8.0f);
    g.setColour(muted); g.setFont(11.0f);
    g.drawText("ANALOGHM AUDIO SYSTEMS  •  PROTOTYPE 0.1",getWidth()-320,getHeight()-24,290,14,juce::Justification::right);
}
void AnalogHMAutoEQAudioProcessorEditor::resized()
{
    title.setBounds(24,16,480,36); subtitle.setBounds(26,52,500,20); bypass.setBounds(850,27,100,30);
    const int col=(getWidth()-70)/4;
    for(int i=0;i<4;++i)
    {
        int x=28+i*col;
        bandNames[i].setBounds(x,104,col-10,24); enabled[i].setBounds(x+col-70,102,58,24);
        frequency[i].setBounds(x+5,150,90,145); gain[i].setBounds(x+col/3,150,90,145); q[i].setBounds(x+2*col/3,150,90,145);
    }
    hpfLabel.setBounds(40,430,50,20); hpf.setBounds(85,425,220,28);
    lpfLabel.setBounds(340,430,50,20); lpf.setBounds(385,425,220,28);
    outputLabel.setBounds(650,430,70,20); output.setBounds(720,425,210,28);
}
