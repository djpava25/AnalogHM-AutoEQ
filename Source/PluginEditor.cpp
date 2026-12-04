#include "PluginEditor.h"
using namespace juce;
namespace
{
constexpr int W=1000,H=550;
const Colour bg(0xff171b1d), rail(0xff242a2c), panel(0xff2b3134), label(0xffc7cbc7),
    white(0xfff0e9d7), ink(0xff101517), amber(0xffe8b76d), mint(0xff5ed9ba), muted(0xff919d9b);
const std::array<Colour,4> colours {{Colour(0xffc28e5f),Colour(0xff629ac4),Colour(0xff83a980),Colour(0xffc26a63)}};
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
    auto rect=b.getLocalBounds().toFloat().reduced(.8f);
    Colour c=b.getToggleState() ? mint : Colour(0xff363d40);
    if (b.getName()=="learn") c=b.getToggleState() ? amber : Colour(0xff24594e);
    g.setColour(c.brighter(down ? .18f : (hover ? .08f : 0.f))); g.fillRoundedRectangle(rect,4);
    g.setColour(b.getToggleState() ? c.brighter(.2f) : Colour(0xff515a5c)); g.drawRoundedRectangle(rect,4,1);
}
void ConsoleLook::drawRotarySlider(Graphics& g,int x,int y,int width,int height,float pos,float start,float end,Slider& s)
{
    const float r=jmin(width,height)*.39f, cx=x+width*.5f,cy=y+height*.5f;
    if (r<2) return;
    const float angle=start+pos*(end-start);
    auto point=[&](float a,float radius){return Point<float>{cx+radius*std::sin(a),cy-radius*std::cos(a)};};
    for (int i=0;i<=10;++i)
    {
        float a=start+(end-start)*i/10; auto p1=point(a,r+3),p2=point(a,r+5);
        g.setColour(i%5==0 ? label : muted.withAlpha(.6f)); g.drawLine({p1,p2},1.2f);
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
    g.setColour(Colours::black.withAlpha(.55f)); g.fillEllipse(body.translated(0,2));
    auto accent=s.findColour(Slider::rotarySliderFillColourId);
    g.setGradientFill(ColourGradient(accent.brighter(.23f),cx-r,cy-r,accent.darker(.52f),cx+r,cy+r,false)); g.fillEllipse(body);
    g.setColour(white.withAlpha(.25f)); g.drawEllipse(body.reduced(1),1);
    g.setColour(white); g.drawLine({point(angle,r*.22f),point(angle,r*.83f)},2.6f);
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
    labelSetup(title,"AnalogHM  /  AutoEQ",25,white); labelSetup(status,"",12,mint);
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
    const Rectangle<float> chart(326,79,348,103);
    g.setColour(ink);g.fillRoundedRectangle(chart.expanded(10,6),5);
    const double sr=p.rate.load(), top=std::min(sr*.475,20000.);
    auto xFor=[&](double hz){return chart.getX()+(float)(std::log(hz/20)/std::log(top/20))*chart.getWidth();};
    auto yFor=[&](double db){return chart.getCentreY()-(float)std::clamp(db,-24.,24.)*chart.getHeight()/48.f;};
    for(double db:{-12.,0.,12.})
    { g.setColour(db==0?Colour(0xff475253):rail); g.drawHorizontalLine(roundToInt(yFor(db)),chart.getX(),chart.getRight()); }
    for(double hz:{50.,100.,250.,500.,1000.,2000.,5000.,10000.})
    {
        if(hz>=top) continue;
        float x=xFor(hz);g.setColour(rail);g.drawVerticalLine(roundToInt(x),chart.getY(),chart.getBottom());
        if(hz==100 || hz==1000 || hz==10000) type(g,hz==100?"100":(hz==1000?"1k":"10k"),10,muted,(int)x-14,184,28,14,Justification::centred);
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
    if(available && guides){current.bands=suggested;current.eq=true;paintCurve(current,mint,1.3f);}
}
void AnalogHMAutoEQAudioProcessorEditor::paint(Graphics& g)
{
    g.fillAll(bg); Graphics::ScopedSaveState save(g);g.addTransform(AffineTransform::scale((float)getWidth()/W,(float)getHeight()/H));
    g.setGradientFill(ColourGradient(Colour(0xff343a3d),0,0,bg,0,54,false));g.fillRect(0,0,W,54);
    g.setColour(amber);g.fillRect(0,0,5,54);
    type(g,"ANALOGHM AUDIO",12,muted,765,12,210,30,Justification::centredRight);
    g.setColour(rail);g.fillRoundedRectangle(12,61,976,149,7); drawGraph(g);
    auto drawMeter=[&](int x,float peak){
        g.setColour(ink);g.fillRoundedRectangle((float)x,75,7,119,2);
        const float level=jlimit(0.f,1.f,(Decibels::gainToDecibels(peak,-60.f)+60)/60);
        g.setColour(peak>1.f?Colour(0xffff795d):mint);g.fillRect((float)x,194-level*119,7.f,level*119);
    };
    drawMeter(118,p.inputPeak.load());drawMeter(873,p.outputPeak.load());
    type(g,"STYLE",11,muted,144,122,125,18);type(g,"PROFILE",11,muted,704,122,120,18);
    g.setGradientFill(ColourGradient(panel,0,220,Colour(0xff24292c),0,487,false));g.fillRoundedRectangle(12,218,976,264,6);
    const int split[]={145,309,485,661,826};
    for(int x:split){g.setColour(Colour(0xff485052));g.drawVerticalLine(x,234,465);}
    const char* names[]={"FILTERS","LF","LOW MID","HIGH MID","HF","GAIN"};
    const int xs[]={24,158,322,497,674,840};
    for(int i=0;i<6;++i)type(g,names[i],13,i==0 || i==5 ? label : colours[(size_t)i-1].brighter(.25f),xs[i],224,100,27);
    g.setColour(rail);g.fillRect(0,492,W,58);
    if(p.progress.load()>=0){g.setColour(mint);g.fillRect(12.f,205.f,976.f*jlimit(0.f,1.f,p.progress.load()),2.f);}
}
void AnalogHMAutoEQAudioProcessorEditor::resized()
{
    surface.setBounds(0,0,W,H);surface.setTransform(AffineTransform::scale((float)getWidth()/W,(float)getHeight()/H));
    title.setBounds(20,4,330,45);status.setBounds(689,180,179,19);bypass.setBounds(348,13,81,26);
    auto dial=[&](int i,int x,int y,int w,int h){
        auto& d=dials[(size_t)i];d.caption.setBounds(x,y,w,16);d.knob.setBounds(x,y+16,w,h-16);
    };
    dial(12,25,72,80,119);autoApply.setBounds(143,82,71,27);set.setBounds(222,82,70,27);style.setBounds(143,143,149,30);
    reset.setBounds(704,82,67,27);listen.setBounds(779,82,77,27);profile.setBounds(704,143,152,30);
    learn.setBounds(895,103,76,46);
    hp.setBounds(24,255,50,23);dial(10,64,249,77,105);
    lp.setBounds(24,380,50,23);dial(11,64,365,77,105);
    auto band=[&](int i,int start,int x,bool mid){
        bandOn[(size_t)i].setBounds(x+104,227,43,23);
        dial(start,x+5,255,75,104);dial(start+1,x+74,363,75,105);
        if(mid)dial(start+2,x+78,255,75,104);
    };
    band(0,0,151,false);band(1,2,315,true);band(2,5,491,true);band(3,8,667,false);
    loBell.setBounds(241,278,53,27);hiBell.setBounds(755,278,53,27);
    mode.setBounds(345,405,52,26);eq.setBounds(516,405,51,26);
    dial(13,858,250,81,107);dial(14,858,363,81,105);
    undo.setBounds(15,508,49,25);redo.setBounds(68,508,48,25);
    bankA.setBounds(128,508,32,25);bankB.setBounds(164,508,32,25);copy.setBounds(200,508,49,25);
    prev.setBounds(288,507,27,28);presets.setBounds(319,507,225,28);next.setBounds(548,507,27,28);
    match.setBounds(609,507,104,28);zoom.setBounds(828,507,89,28);help.setBounds(931,507,44,28);
}
