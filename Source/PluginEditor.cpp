#include "PluginEditor.h"
using namespace juce;
namespace
{
constexpr int W=1000,H=500;
const Colour bg(0xff171818), rail(0xff282929), panel(0xff343634), label(0xffc7cbc7),
    white(0xfff0e9d7), ink(0xff101517), amber(0xffe8b76d), mint(0xff58d6b4), muted(0xff919d9b);
const std::array<Colour,4> colours {{Colour(0xffb3a08a),Colour(0xff4d91bd),Colour(0xff64956c),Colour(0xffbd514b)}};
const char* const bandIds[]={"LF","LMF","HMF","HF"};
const StringArray factories {"Default","Vocal presence","Drum weight","Warm balance"};
void type(Graphics& g,const String& s,float size,Colour c,int x,int y,int w,int h,Justification align=Justification::centredLeft)
{
    g.setColour(c); g.setFont(Font(FontOptions(size))); g.drawText(s,x,y,w,h,align);
}
}
ConsoleLook::ConsoleLook()
{
    setColour(ComboBox::backgroundColourId,ink); setColour(ComboBox::textColourId,white);
    setColour(ComboBox::outlineColourId,Colour(0xff465051));
    setColour(PopupMenu::backgroundColourId,rail); setColour(PopupMenu::textColourId,white);
    setColour(PopupMenu::highlightedBackgroundColourId,Colour(0xff365e56));
    setColour(TextButton::textColourOffId,label); setColour(TextButton::textColourOnId,ink);
    setColour(Slider::textBoxTextColourId,white); setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
    setColour(Slider::textBoxBackgroundColourId,Colours::transparentBlack);
}
void ConsoleLook::drawButtonBackground(Graphics& g,Button& b,const Colour&,bool hover,bool down)
{
    const auto frame=b.getLocalBounds().toFloat().reduced(.5f);
    const auto face=frame.reduced(2).translated(0,down ? 1.f : 0.f);
    const bool lit=b.getToggleState(), learning=b.getName()=="learn";
    auto top=lit ? Colour(0xffffe3a6) : Colour(0xff6a6c69);
    auto bottom=lit ? Colour(0xffc99147) : Colour(0xff303230);
    if (learning) { top=Colour(0xff303b36); bottom=Colour(0xff1b2420); }
    if (!b.isEnabled()) { top=top.darker(.45f); bottom=bottom.darker(.25f); }
    if (hover) top=top.brighter(.12f);
    g.setColour(Colour(0xff151615)); g.fillRoundedRectangle(frame,3);
    g.setGradientFill(ColourGradient(top,0,face.getY(),bottom,0,face.getBottom(),false));
    g.fillRoundedRectangle(face,2);
    g.setColour(Colours::white.withAlpha(lit ? .42f : .24f));
    g.drawHorizontalLine(roundToInt(face.getY()+1),face.getX()+2,face.getRight()-2);
    if (learning)
    {
        const auto lamp=Rectangle<float>(17,17).withCentre({face.getX()+16,face.getCentreY()});
        const Colour light=lit ? amber : mint;
        g.setColour(Colour(0xff0d1713)); g.fillEllipse(lamp.expanded(2));
        g.setGradientFill(ColourGradient(light.brighter(.27f),lamp.getX(),lamp.getY(),
                                          light.darker(.38f),lamp.getRight(),lamp.getBottom(),false));
        g.fillEllipse(lamp);
    }
}
void ConsoleLook::drawButtonText(Graphics& g,TextButton& button,bool hover,bool down)
{
    if (button.getName()!="learn")
    {
        LookAndFeel_V4::drawButtonText(g,button,hover,down);
        return;
    }
    type(g,button.getButtonText(),13,white,29,down ? 1 : 0,button.getWidth()-33,button.getHeight(),Justification::centred);
}
void ConsoleLook::drawRotarySlider(Graphics& g,int x,int y,int width,int height,float pos,float start,float end,Slider& s)
{
    const float r=jmin(width,height)*.43f, cx=x+width*.5f,cy=y+height*.5f;
    if (r<2) return;
    const float angle=start+pos*(end-start);
    auto point=[&](float a,float radius){return Point<float>{cx+radius*std::sin(a),cy-radius*std::cos(a)};};
    for (int i=0;i<=10;++i)
    {
        float a=start+(end-start)*i/10; auto p1=point(a,r+3),p2=point(a,r+5);
        g.setColour(i%5==0 ? label : muted.withAlpha(.65f)); g.drawLine({p1,p2},i%5==0 ? 1.4f : .7f);
    }
    if (s.getProperties().contains("guide"))
    {
        const float guide=(float)s.getProperties()["guide"], a=start+guide*(end-start);
        if (std::abs(guide-pos)>.006f)
        {
            Path arc; arc.addCentredArc(cx,cy,r+2,r+2,0,jmin(a,angle),jmax(a,angle),true);
            g.setColour(mint); g.strokePath(arc,PathStrokeType(2.2f));
            auto p1=point(a,r),p2=point(a,r+6); g.drawLine({p1,p2},2.2f);
        }
    }
    auto body=Rectangle<float>(2*r,2*r).withCentre({cx,cy});
    g.setColour(Colours::black.withAlpha(.65f)); g.fillEllipse(body.expanded(2).translated(0,3));
    g.setGradientFill(ColourGradient(Colour(0xff777875),cx-r,cy-r,Colour(0xff202120),cx+r,cy+r,false));
    g.fillEllipse(body);
    for (int i=0;i<36;++i)
    {
        const float ridge=MathConstants<float>::twoPi*i/36.f;
        g.setColour(i%2 ? Colour(0xff696d68) : Colour(0xff242724));
        g.drawLine({point(ridge,r*.82f),point(ridge,r*.975f)},1);
    }
    const auto accent=s.findColour(Slider::rotarySliderFillColourId);
    const auto cap=body.reduced(r*.15f).translated(0,-1);
    g.setGradientFill(ColourGradient(accent.brighter(.33f),cx-r,cy-r,accent.darker(.75f),cx+r,cy+r,false));
    g.fillEllipse(cap);
    g.setColour(white.withAlpha(.28f)); g.drawEllipse(cap,1);
    g.setColour(Colours::black.withAlpha(.17f)); g.drawEllipse(cap.reduced(2),.7f);
    g.setColour(white); g.drawLine({point(angle,r*.31f),point(angle,r*.77f)},2.3f);
}
AnalogHMAutoEQAudioProcessorEditor::AnalogHMAutoEQAudioProcessorEditor(P& proc)
    : AudioProcessorEditor(&proc),p(proc),
      presetDirectory(File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("AnalogHM").getChildFile("AutoEQ").getChildFile("Presets"))
{
    setLookAndFeel(&look); addAndMakeVisible(surface);
    auto labelSetup=[&](Label& l,String name,float size,Colour c){
        surface.addAndMakeVisible(l); l.setText(name,dontSendNotification); l.setFont(Font(FontOptions(size)));
        l.setColour(Label::textColourId,c); l.setInterceptsMouseClicks(false,false);
    };
    labelSetup(title,"AnalogHM AutoEQ",26,white);
    title.setFont(Font(FontOptions(26.f,Font::bold))); labelSetup(status,"",12,mint);
    auto action=[&](TextButton& b,String text,String tip) {
        b.setButtonText(text); b.setTooltip(tip); surface.addAndMakeVisible(b);
    };
    auto toggle=[&](TextButton& b,String text,String id,String tip) {
        action(b,text,tip); b.setClickingTogglesState(true); toggles.push_back(std::make_unique<BA>(p.parameters,id,b));
    };
    toggle(bypass,"Bypass","BYPASS","Compare with the unprocessed input.");
    toggle(autoApply,"Auto","AUTO","Apply the suggestion after learning or changing the target.");
    toggle(mode,"Black","BLACK","Off selects Brown. Black uses a steeper high-pass and tighter mid bands.");
    toggle(eq,"EQ in","EQ_IN","Engage the four bands. Pass filters have independent switches.");
    toggle(loBell,"Bell","LF_BELL","Switch the low shelf to a bell.");
    toggle(hiBell,"Bell","HF_BELL","Switch the high shelf to a bell.");
    toggle(hp,"HP in","HP_ON","Engage the high-pass filter.");
    toggle(lp,"LP in","LP_ON","Engage the low-pass filter.");
    toggle(match,"Level match","MATCH","Match processed and input RMS for comparison, within 9 dB.");
    for (int i=0;i<4;++i) toggle(bandOn[(size_t)i],"In",String(bandIds[i])+"_ON","Enable this band.");
    action(set,"Set","Apply the displayed suggestion to the four bands.");
    action(reset,"Reset","Flatten the EQ and disengage both pass filters.");
    action(listen,"Audition","Hold to hear the suggestion, then release to return.");
    action(learn,"Learn","Capture ten seconds of active audio. Click again to cancel."); learn.setName("learn");
    set.onClick=[this]{ p.applySuggestion(); }; reset.onClick=[this]{ p.resetEQ(); };
    learn.onClick=[this]{ p.learn(p.progress.load()<0); };
    listen.onStateChange=[this]{ p.audition.store(listen.isDown() && p.hasCapture()); };
    action(undo,"Undo","Undo a parameter edit."); action(redo,"Redo","Redo an edit.");
    undo.onClick=[this]{ p.parameters.copyState(); p.history.undo(); };
    redo.onClick=[this]{ p.parameters.copyState(); p.history.redo(); };
    action(bankA,"A","Recall comparison slot A."); action(bankB,"B","Recall comparison slot B.");
    action(copy,"Copy","Copy the current slot to the other slot.");
    bankA.onClick=[this]{p.selectSlot(0);}; bankB.onClick=[this]{p.selectSlot(1);}; copy.onClick=[this]{p.copySlot();};
    for(auto* c:{&profile,&style,&presets,&zoom}) surface.addAndMakeVisible(*c);
    profile.addItemList(P::profiles,1); style.addItemList(P::styles,1);
    profileLink=std::make_unique<CA>(p.parameters,"PROFILE",profile); styleLink=std::make_unique<CA>(p.parameters,"STYLE",style);
    profile.setTooltip("Instrument or bus target."); style.setTooltip("Recalculate using the stored capture.");
    refreshPresets(); presets.setSelectedId(1,dontSendNotification);
    presets.onChange=[this]{choosePreset();};
    action(prev,"<","Previous preset."); action(next,">","Next preset.");
    prev.onClick=[this]{const int count=factories.size()+userPresets.size();loadPreset((lastPreset+count-2)%count+1);};
    next.onClick=[this]{const int count=factories.size()+userPresets.size();loadPreset(lastPreset%count+1);};
    for (int pc:{50,75,100,125,150,175,200}) zoom.addItem(String(pc)+"%",pc);
    zoom.setSelectedId(100,dontSendNotification); zoom.setTooltip("Interface size.");
    zoom.onChange=[this]{ const int z=zoom.getSelectedId(); if (z>0) setSize(W*z/100,H*z/100); };
    action(help,"?","Help and suggestion indicators.");
    help.onClick=[this]{showHelpMenu();};
    const char* dialNames[]={"Frequency","Gain","Frequency","Gain","Q","Frequency","Gain","Q","Frequency","Gain","High pass","Low pass","Intensity","Input","Output"};
    const char* dialIds[]={"LF_FREQ","LF_GAIN","LMF_FREQ","LMF_GAIN","LMF_Q","HMF_FREQ","HMF_GAIN","HMF_Q","HF_FREQ","HF_GAIN","HP_HZ","LP_HZ","INTENSITY","INPUT","OUT_DB"};
    for (size_t i=0;i<dials.size();++i)
    {
        auto& d=dials[i]; auto& s=d.knob;
        labelSetup(d.caption,dialNames[i],12,label); d.caption.setJustificationType(Justification::centred);
        surface.addAndMakeVisible(s); s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(Slider::TextBoxBelow,false,74,19);
        Colour shade=i<2 ? colours[0] : (i<5 ? colours[1] : (i<8 ? colours[2] : (i<10 ? colours[3] : (i==12 ? amber : muted))));
        s.setColour(Slider::rotarySliderFillColourId,shade);
        if(i!=10 && i!=11 && i!=14) d.link=std::make_unique<SA>(p.parameters,dialIds[i],s);
        s.setTooltip(String(dialNames[i])+" (double-click for default; type a value below)");
    }
    attachTrims();
    p.displayActive=true; setResizable(true,true); setResizeLimits(W/2,H/2,2*W,2*H);
    if(auto* c=getConstrainer()) c->setFixedAspectRatio((double)W/H);
    setSize(W,H); timerCallback(); startTimerHz(24);
}
AnalogHMAutoEQAudioProcessorEditor::~AnalogHMAutoEQAudioProcessorEditor()
{
    stopTimer(); p.audition=false; p.displayActive=false; setLookAndFeel(nullptr);
}
void AnalogHMAutoEQAudioProcessorEditor::showHelpMenu()
{
    PopupMenu menu;
    menu.addSectionHeader("AnalogHM AutoEQ " JucePlugin_VersionString);
    menu.addItem(1,"Show suggestion guides",true,guides);
    menu.addItem(2,"Learn and compare");
    const Component::SafePointer<AnalogHMAutoEQAudioProcessorEditor> editor(this);
    menu.showMenuAsync(PopupMenu::Options().withTargetComponent(&help),[editor](int item)
    {
        if (!editor) return;
        if (item==1) editor->guides=!editor->guides;
        if (item==2) AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon,"Learn and compare",
            "Play a representative passage and press Learn. Silence pauses the capture. Choose a source and style. Hold Audition to preview, press Set to apply, or enable Auto. Green guides mark the suggestion. Level match compensates the output while comparing.");
    });
}
void AnalogHMAutoEQAudioProcessorEditor::attachTrims()
{
    wasLegacy=p.legacy.load();
    for (auto entry:std::array<std::pair<int,String>,3>{{{10,wasLegacy?"HPF":"HP_HZ"},{11,wasLegacy?"LPF":"LP_HZ"},{14,wasLegacy?"OUTPUT":"OUT_DB"}}})
    {
        auto& d=dials[(size_t)entry.first]; d.link.reset(); d.link=std::make_unique<SA>(p.parameters,entry.second,d.knob);
    }
}
void AnalogHMAutoEQAudioProcessorEditor::refreshPresets()
{
    presets.clear(dontSendNotification); presets.addSectionHeading("Factory"); presets.addItemList(factories,1);
    userPresets=presetDirectory.findChildFiles(File::findFiles,false,"*.xml"); userPresets.sort();
    if (!userPresets.isEmpty()) presets.addSectionHeading("User");
    for (int i=0;i<userPresets.size();++i) presets.addItem(userPresets[i].getFileNameWithoutExtension(),factories.size()+1+i);
    presets.addSeparator(); presets.addItem("Save as...",10001); presets.addItem("Revert preset",10002);
    if(lastPreset>factories.size()) presets.addItem("Delete user preset...",10003);
}
void AnalogHMAutoEQAudioProcessorEditor::loadPreset(int id)
{
    if(id>=1 && id<=factories.size()) p.factory(id-1);
    else if(id>factories.size() && id<=factories.size()+userPresets.size())
    {
        auto xml=XmlDocument::parse(userPresets[id-factories.size()-1]);
        if(!xml || !xml->hasTagName("Slot")) return;
        p.restore(ValueTree::fromXml(*xml));
    }
    else return;
    lastPreset=id; lastPresetState=p.snapshot(); refreshPresets(); presets.setSelectedId(id,dontSendNotification);
}
void AnalogHMAutoEQAudioProcessorEditor::savePreset()
{
    auto* dialog=new AlertWindow("Save preset","Give this setting a name.",MessageBoxIconType::NoIcon);
    dialog->addTextEditor("name","","Name"); dialog->addButton("Save",1,KeyPress(KeyPress::returnKey)); dialog->addButton("Cancel",0,KeyPress(KeyPress::escapeKey));
    auto save=[safe=Component::SafePointer<AnalogHMAutoEQAudioProcessorEditor>(this),dialog](int result){
        if (!safe || result!=1) return;
        auto name=File::createLegalFileName(dialog->getTextEditorContents("name").trim()).substring(0,90);
        if (name.isEmpty()) return;
        auto file=safe->presetDirectory.getNonexistentChildFile(name,".xml");
        auto xml=safe->p.snapshot().createXml();
        if (!safe->presetDirectory.createDirectory() || !xml || !file.replaceWithText(xml->toString()))
        { AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"Save preset","The preset could not be written."); return; }
        safe->refreshPresets(); safe->lastPreset=factories.size()+safe->userPresets.indexOf(file)+1;
        safe->lastPresetState=safe->p.snapshot(); safe->refreshPresets(); safe->presets.setSelectedId(safe->lastPreset,dontSendNotification);
    };
    dialog->enterModalState(true,ModalCallbackFunction::create(save),true);
}
void AnalogHMAutoEQAudioProcessorEditor::choosePreset()
{
    const int id=presets.getSelectedId();
    if (id<10000) {loadPreset(id);return;}
    presets.setSelectedId(lastPreset,dontSendNotification);
    if(id==10001) savePreset();
    if(id==10002) { if(lastPresetState.isValid()) p.restore(lastPresetState); else loadPreset(lastPreset); }
    if(id==10003 && lastPreset>factories.size())
    {
        const File file=userPresets[lastPreset-factories.size()-1];
        AlertWindow::showOkCancelBox(MessageBoxIconType::QuestionIcon,"Delete preset",file.getFileNameWithoutExtension(),
            "Delete","Cancel",this,ModalCallbackFunction::create([safe=Component::SafePointer<AnalogHMAutoEQAudioProcessorEditor>(this),file](int r){
                if(safe && r && file.deleteFile()) safe->loadPreset(1);
            }));
    }
}
void AnalogHMAutoEQAudioProcessorEditor::timerCallback()
{
    if(wasLegacy!=p.legacy.load()) attachTrims();
    available=p.hasCapture(); suggested=p.recommendation();
    const auto values=p.settings(); const float progress=p.progress.load();
    const String state=progress>=0 ? "Listening  "+String(progress*10,1)+" / 10 s"
                                  : (available ? "Reference captured" : "Ready to learn");
    status.setText(state,dontSendNotification);
    learn.setButtonText(progress>=0?"Cancel":"Learn"); learn.setToggleState(progress>=0,dontSendNotification);
    bool different=!values.eq;
    constexpr int freqDial[]{0,2,5,8},gainDial[]{1,3,6,9};
    auto mark=[&](int i,float target){
        auto& s=dials[(size_t)i].knob;
        if(available && guides) s.getProperties().set("guide",(float)s.valueToProportionOfLength(target));
        else s.getProperties().remove("guide");
        s.repaint();
    };
    for(size_t i=0;i<4;++i)
    {
        const auto b=suggested[i], a=values.bands[i];
        different|=std::abs(a.db-b.db)>.06f || std::abs(a.hz-b.hz)>.6f || std::abs(a.q-b.q)>.012f || a.bell!=b.bell || !a.on;
        mark(freqDial[i],b.hz); mark(gainDial[i],b.db);
        if (i==1 || i==2) mark(i==1?4:7,b.q);
        bandOn[i].setButtonText(available && guides && !a.on ? "In *" : "In");
    }
    loBell.setButtonText(available && guides && suggested[0].bell!=values.bands[0].bell ? "Bell *":"Bell");
    hiBell.setButtonText(available && guides && suggested[3].bell!=values.bands[3].bell ? "Bell *":"Bell");
    listen.setEnabled(available); set.setEnabled(available && different);
    bankA.setToggleState(p.slot()==0,dontSendNotification); bankB.setToggleState(p.slot()==1,dontSendNotification);
    undo.setEnabled(p.history.canUndo()); redo.setEnabled(p.history.canRedo());
    repaint();
}
void AnalogHMAutoEQAudioProcessorEditor::drawGraph(Graphics& g)
{
    const Rectangle<float> chart(308,82,386,99);
    const auto bezel=Rectangle<float>(295,70,412,133);
    g.setColour(Colour(0xff101111)); g.fillRoundedRectangle(bezel,4);
    g.setColour(Colour(0xff626460)); g.drawRoundedRectangle(bezel,4,1);
    g.setGradientFill(ColourGradient(Colour(0xff101715),0,chart.getY(),Colour(0xff202925),0,chart.getBottom(),false));
    g.fillRect(chart);
    const double sr=p.rate.load(), top=std::min(sr*.475,20000.);
    auto xFor=[&](double hz){return chart.getX()+(float)(std::log(hz/20)/std::log(top/20))*chart.getWidth();};
    auto yFor=[&](double db){return chart.getCentreY()-(float)std::clamp(db,-24.,24.)*chart.getHeight()/48.f;};
    for(double db:{-12.,0.,12.})
    { g.setColour(db==0?Colour(0xff475253):rail); g.drawHorizontalLine(roundToInt(yFor(db)),chart.getX(),chart.getRight()); }
    for(double hz:{50.,100.,200.,500.,1000.,2000.,5000.,10000.})
    {
        if(hz>=top) continue;
        float x=xFor(hz);g.setColour(rail);g.drawVerticalLine(roundToInt(x),chart.getY(),chart.getBottom());
        const auto tick=hz>=1000 ? String(int(hz/1000))+"k" : String(int(hz));
        type(g,tick,10,muted,(int)x-14,184,28,14,Justification::centred);
    }
    Path spectrum; spectrum.startNewSubPath(chart.getX(),chart.getBottom());
    for(size_t i=0;i<ahm::bins && ahm::centre(i)<top;++i)
    {
        double db=10*std::log10(std::max(1.e-12,(double)p.spectrum[i].load()));
        spectrum.lineTo(xFor(ahm::centre(i)),chart.getBottom()-(float)std::clamp((db+84)/84.,0.,1.)*chart.getHeight());
    }
    spectrum.lineTo(chart.getRight(),chart.getBottom());spectrum.closeSubPath();
    g.setColour(Colour(0xff5e7775).withAlpha(.35f));g.fillPath(spectrum);
    auto paintCurve=[&](const ahm::Settings& s,Colour colour,float stroke){
        ahm::Transfer tf(s,sr);Path path;
        for(int i=0;i<=174;++i)
        {
            double hz=20*std::pow(top/20,i/174.);float x=chart.getX()+chart.getWidth()*i/174.f;
            float y=yFor(ahm::dbGain(tf.magnitude(hz,sr)));
            if(i==0)path.startNewSubPath(x,y);else path.lineTo(x,y);
        }
        g.setColour(colour);g.strokePath(path,PathStrokeType(stroke));
    };
    auto current=p.settings();paintCurve(current,white,2);
    if(available && guides){current.bands=suggested;current.eq=true;paintCurve(current,mint,1.6f);}
}
void AnalogHMAutoEQAudioProcessorEditor::paint(Graphics& g)
{
    g.fillAll(bg); Graphics::ScopedSaveState save(g);g.addTransform(AffineTransform::scale((float)getWidth()/W,(float)getHeight()/H));
    auto plate=[&](Rectangle<float> bounds,Colour top,Colour base)
    {
        g.setGradientFill(ColourGradient(top,0,bounds.getY(),base,0,bounds.getBottom(),false));
        g.fillRect(bounds);
        g.setColour(Colours::white.withAlpha(.20f));
        g.drawHorizontalLine(roundToInt(bounds.getY()),bounds.getX(),bounds.getRight());
        for (int y=roundToInt(bounds.getY())+3;y<bounds.getBottom();y+=2)
        {
            g.setColour(Colours::white.withAlpha(y%4 ? .006f : .011f));
            g.drawHorizontalLine(y,bounds.getX(),bounds.getRight());
        }
    };
    auto screw=[&](float x,float y)
    {
        g.setColour(Colour(0xff181918)); g.fillEllipse(x-4,y-3,8,8);
        g.setColour(Colour(0xff72736e)); g.fillEllipse(x-3,y-3,6,6);
        g.setColour(Colour(0xff272827)); g.drawLine(x-2,y+1,x+2,y-1,1.2f);
    };
    plate({0,0,W,53},Colour(0xff454843),Colour(0xff292c28));
    g.setColour(amber); g.fillRect(19,12,3,28);
    screw(985,26);
    plate({12,61,976,149},Colour(0xff202220),Colour(0xff292b28));
    drawGraph(g);
    auto drawMeter=[&](int x,float peak)
    {
        g.setColour(Colour(0xff121412)); g.fillRect(x-2,74,11,122);
        const float level=jlimit(0.f,1.f,(Decibels::gainToDecibels(peak,-60.f)+60)/60);
        for (int i=0;i<24;++i)
        {
            const auto lit=i>=22 ? Colour(0xffef9c65) : mint;
            g.setColour(i<level*24 ? lit : Colour(0xff303934));
            g.fillRect(x,190-i*5,7,3);
        }
    };
    drawMeter(118,p.inputPeak.load()); drawMeter(873,p.outputPeak.load());
    type(g,"STYLE",11,label,139,123,125,16); type(g,"PROFILE",11,label,725,123,120,16);
    plate({12,218,976,216},panel,Colour(0xff242724));
    const int split[]={145,309,485,661,826};
    for (int x:split)
    {
        g.setColour(Colour(0xff191a19)); g.drawVerticalLine(x,225,428);
        g.setColour(Colour(0xff5f625e)); g.drawVerticalLine(x+1,225,428);
    }
    screw(20,425); screw(980,425);
    const char* names[]={"FILTERS","LF","LOW MID","HIGH MID","HF","GAIN"};
    const int xs[]={24,158,322,497,674,840};
    for(int i=0;i<6;++i)
    {
        const auto accent=i==0 || i==5 ? label : colours[(size_t)i-1].brighter(.25f);
        g.setColour(accent); g.fillRect(xs[i],233,3,11);
        type(g,names[i],12,accent,xs[i]+9,225,94,27);
    }
    plate({0,442,W,58},Colour(0xff272827),Colour(0xff181918));
    if(p.progress.load()>=0){g.setColour(mint);g.fillRect(12.f,205.f,976.f*jlimit(0.f,1.f,p.progress.load()),2.f);}
}
void AnalogHMAutoEQAudioProcessorEditor::resized()
{
    surface.setBounds(0,0,W,H);surface.setTransform(AffineTransform::scale((float)getWidth()/W,(float)getHeight()/H));
    title.setBounds(28,4,315,45);status.setBounds(724,180,137,19);bypass.setBounds(884,13,81,26);
    auto dial=[&](int i,int x,int y,int w,int h){
        auto& d=dials[(size_t)i];d.caption.setBounds(x,y,w,16);d.knob.setBounds(x,y+16,w,h-16);
    };
    dial(12,25,72,80,119);autoApply.setBounds(137,82,70,27);set.setBounds(214,82,69,27);style.setBounds(137,142,146,30);
    reset.setBounds(722,82,63,27);listen.setBounds(791,82,71,27);profile.setBounds(722,142,140,30);
    learn.setBounds(893,101,85,48);
    hp.setBounds(24,271,40,23);dial(10,64,249,77,82);
    lp.setBounds(24,352,40,23);dial(11,64,333,77,95);
    auto band=[&](int i,int start,int x,bool mid){
        bandOn[(size_t)i].setBounds(x+104,227,43,23);
        dial(start,x+5,253,75,82);dial(start+1,x+40,337,75,93);
        if(mid)dial(start+2,x+78,253,75,82);
    };
    band(0,0,151,false);band(1,2,315,true);band(2,5,491,true);band(3,8,667,false);
    loBell.setBounds(241,278,53,27);hiBell.setBounds(755,278,53,27);
    mode.setBounds(348,13,66,26);eq.setBounds(424,13,64,26);
    dial(13,858,250,81,85);dial(14,858,337,81,89);
    undo.setBounds(15,458,49,25);redo.setBounds(68,458,48,25);
    bankA.setBounds(128,458,32,25);bankB.setBounds(164,458,32,25);copy.setBounds(200,458,49,25);
    prev.setBounds(288,457,27,28);presets.setBounds(319,457,225,28);next.setBounds(548,457,27,28);
    match.setBounds(609,457,104,28);zoom.setBounds(828,457,89,28);help.setBounds(931,457,44,28);
}
