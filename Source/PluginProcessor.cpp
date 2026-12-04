#include "PluginProcessor.h"
#include "PluginEditor.h"

using Processor = AnalogHMAutoEQAudioProcessor;
using namespace juce;
const StringArray Processor::profiles {"Universal","Kick","Snare","Vocal","Bass","Guitar","Keys","Drum bus"};
const StringArray Processor::styles {"Neutral","Warm","Bright"};
namespace {
const StringArray ids {"LF","LMF","HMF","HF"};
constexpr float low[] {30,200,600,1500}, high[] {450,2500,7000,16000};
}
Processor::State::ParameterLayout Processor::createParameterLayout()
{
    State::ParameterLayout layout;
    auto flag = [&](String id,String name,bool d) {
        layout.add(std::make_unique<AudioParameterBool>(ParameterID{id,1},name,d));
    };
    auto knob = [&](String id,String name,float lo,float hi,float step,float skew,float d,String unit) {
        layout.add(std::make_unique<AudioParameterFloat>(ParameterID{id,1},name,NormalisableRange<float>{lo,hi,step,skew},d,
                   AudioParameterFloatAttributes().withLabel(unit)));
    };
    // Preserve legacy IDs, order and normalization for existing host automation lanes.
    flag("BYPASS","Bypass",false);
    knob("HPF","Legacy high pass",20,500,1,.35f,25,"Hz");
    knob("LPF","Legacy low pass",2000,20000,1,.45f,20000,"Hz");
    knob("OUTPUT","Legacy output",-18,18,.1f,1,0,"dB");
    const auto bands = ahm::flatBands();
    for (int i=0;i<4;++i)
    {
        auto id = ids[i]; auto b = bands[(size_t)i];
        flag(id+"_ON",id+" On",true);
        knob(id+"_FREQ",id+" Frequency",low[i],high[i],1,.35f,b.hz,"Hz");
        knob(id+"_GAIN",id+" Gain",-15,15,.1f,1,0,"dB");
        if (i==1 || i==2) knob(id+"_Q",id+" Q",.4f,4,.01f,.5f,1,"");
    }
    knob("HP_HZ","High pass",16,3000,1,.32f,25,"Hz");
    knob("LP_HZ","Low pass",350,22000,1,.45f,20000,"Hz");
    knob("OUT_DB","Output trim",-36,36,.1f,1,0,"dB");
    knob("INPUT","Input trim",-36,36,.1f,1,0,"dB");
    knob("INTENSITY","Intensity",0,200,1,1,100,"%");
    flag("HP_ON","High pass in",false); flag("LP_ON","Low pass in",false);
    flag("EQ_IN","EQ in",true); flag("BLACK","Black voicing",false);
    flag("LF_BELL","LF bell",false); flag("HF_BELL","HF bell",false);
    flag("AUTO","Apply automatically",false); flag("MATCH","Level match",false);
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{"PROFILE",1},"Source profile",profiles,0));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{"STYLE",1},"Target style",styles,0));
    return layout;
}
Processor::AnalogHMAutoEQAudioProcessor()
    : AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true)
                                      .withOutput("Output",AudioChannelSet::stereo(),true)),
      parameters(*this,&history,"PARAMETERS",createParameterLayout())
{
    auto raw = [this](const String& id){ return parameters.getRawParameterValue(id); };
    for (int i=0;i<4;++i)
    {
        auto id = ids[i];
        bandParams[(size_t)i] = {raw(id+"_FREQ"),raw(id+"_GAIN"),i==1 || i==2 ? raw(id+"_Q") : nullptr,
                                 raw(id+"_ON"),i==0 || i==3 ? raw(id+"_BELL") : nullptr};
    }
    bypass=raw("BYPASS"); hp=raw("HP_HZ"); lp=raw("LP_HZ"); output=raw("OUT_DB");
    oldHp=raw("HPF"); oldLp=raw("LPF"); oldOut=raw("OUTPUT"); input=raw("INPUT"); intensity=raw("INTENSITY");
    black=raw("BLACK"); eq=raw("EQ_IN"); hpOn=raw("HP_ON"); lpOn=raw("LP_ON"); match=raw("MATCH");
    profile=raw("PROFILE"); style=raw("STYLE"); automatic=raw("AUTO");
    for (auto& value:spectrum) value.store(0);
    startTimerHz(30);
}
ahm::Settings Processor::settings() const
{
    ahm::Settings s;
    const bool old = legacy.load();
    s.hp=(old ? oldHp : hp)->load(); s.lp=(old ? oldLp : lp)->load(); s.output=(old ? oldOut : output)->load();
    s.input=input->load(); s.intensity=intensity->load(); s.bypass=bypass->load()>.5f;
    s.black=black->load()>.5f; s.eq=eq->load()>.5f; s.match=match->load()>.5f;
    s.hpOn=hpOn->load()>.5f; s.lpOn=lpOn->load()>.5f;
    for (size_t i=0;i<4;++i)
    {
        const auto& p=bandParams[i];
        s.bands[i]={p.hz->load(),p.db->load(),p.q ? p.q->load() : .7071f,
                    p.bell==nullptr || p.bell->load()>.5f,p.on->load()>.5f};
    }
    return s;
}
bool Processor::isBusesLayoutSupported(const BusesLayout& l) const
{
    auto out=l.getMainOutputChannelSet();
    return out==l.getMainInputChannelSet() && (out==AudioChannelSet::mono() || out==AudioChannelSet::stereo());
}
void Processor::prepareToPlay(double sr,int)
{
    rate.store(sr); engine.prepare(sr,settings()); analyser.prepare(sr);
    seenRequest=progress.load()>=0 ? 0u : request.load(); pending={};
}
void Processor::learn(bool start)
{
    unsigned before=request.load(), next;
    do { next=((before/2)+1)*2+(start ? 1u : 0u); } while (!request.compare_exchange_weak(before,next));
    progress.store(start ? 0.f : -1.f);
}
void Processor::processBlock(AudioBuffer<float>& b,MidiBuffer&)
{
    ScopedNoDenormals guard;
    const int channels=jmin(b.getNumChannels(),getTotalNumInputChannels());
    if (channels<1) return;
    for (int ch=channels;ch<b.getNumChannels();++ch) b.clear(ch,0,b.getNumSamples());
    const auto ticket=request.load();
    if (ticket!=seenRequest)
    {
        seenRequest=ticket; pending={};
        if (ticket%2) analyser.begin(); else analyser.cancel();
    }
    auto s=settings();
    if (audition.load())
    {
        const SpinLock::ScopedTryLockType lock(previewLock);
        if (lock.isLocked()) audioPreview=preview;
        s.bands=audioPreview; s.eq=true;
    }
    const bool analyse=analyser.running() || displayActive.load();
    float* left=b.getWritePointer(0);
    float* right=channels>1 ? b.getWritePointer(1) : nullptr;
    float in=0,out=0;
    for (int i=0;i<b.getNumSamples();++i)
    {
        if ((i%64)==0) engine.configure(s);
        const float l=left[i], r=right ? right[i] : 0.f;
        in=jmax(in,std::abs(l),std::abs(r));
        if (analyse) analyser.feed(l,r,channels,pending);
        engine.frame(left+i,right ? right+i : nullptr);
        out=jmax(out,std::abs(left[i]),right ? std::abs(right[i]) : 0.f);
    }
    if (analyser.running() && request.load()==ticket) progress.store(analyser.progress());
    if (pending.valid)
    {
        const SpinLock::ScopedTryLockType lock(mailLock);
        if (lock.isLocked()) { mailbox=pending; readyRequest=ticket; pending={}; }
    }
    // Peak hold with a 24 dB/s release, independent of host block size.
    const float fall=(float)std::exp(-2.7631*b.getNumSamples()/rate.load());
    inputPeak.store(jmax(in,inputPeak.load()*fall)); outputPeak.store(jmax(out,outputPeak.load()*fall));
    if (displayActive.load()) for (size_t i=0;i<ahm::bins;++i) spectrum[i].store((float)analyser.live[i]);
}
ahm::Bands Processor::recommendation() const
{
    const ScopedLock lock(stateLock);
    return preview;
}
bool Processor::hasCapture() const { const ScopedLock lock(stateLock); return learned.valid; }
void Processor::setValue(const String& id,float v)
{
    if (auto* p=parameters.getParameter(id))
    {
        float n=p->convertTo0to1(v);
        if (std::abs(n-p->getValue())>1.e-6f)
        { p->beginChangeGesture(); p->setValueNotifyingHost(n); p->endChangeGesture(); }
    }
}
void Processor::writeBands(const ahm::Bands& bands)
{
    for (int i=0;i<4;++i)
    {
        const auto& b=bands[(size_t)i]; auto id=ids[i];
        setValue(id+"_ON",b.on); setValue(id+"_FREQ",b.hz); setValue(id+"_GAIN",b.db);
        if (i==1 || i==2) setValue(id+"_Q",b.q); else setValue(id+"_BELL",b.bell);
    }
}
void Processor::applySuggestion()
{
    if (!hasCapture()) return;
    history.beginNewTransaction("Apply suggestion"); writeBands(recommendation()); setValue("EQ_IN",1);
    parameters.copyState(); history.beginNewTransaction();
}
void Processor::updateRecommendation(bool apply)
{
    const ScopedLock state(stateLock);
    const auto p=(int)profile->load(), t=(int)style->load(), m=(int)black->load();
    auto next=ahm::recommend(learned,p,t,m!=0);
    {
        const SpinLock::ScopedLockType lock(previewLock); preview=next;
    }
    lastProfile=p; lastStyle=t; lastMode=m; lastAuto=automatic->load()>.5f;
    if (learned.valid && apply && lastAuto) applySuggestion();
}
void Processor::timerCallback()
{
    const ScopedLock lock(stateLock);
    bool fresh=false;
    {
        const SpinLock::ScopedLockType guard(mailLock);
        if (readyRequest!=deliveredRequest && readyRequest==request.load())
        { learned=mailbox; deliveredRequest=readyRequest; progress.store(-1); fresh=true; }
    }
    if (fresh || lastProfile!=(int)profile->load() || lastStyle!=(int)style->load()
        || lastMode!=(int)black->load() || lastAuto!=(automatic->load()>.5f))
        updateRecommendation(true);
}
void Processor::resetEQ()
{
    history.beginNewTransaction("Reset EQ");
    writeBands(ahm::flatBands()); setValue("HP_ON",0); setValue("LP_ON",0);
    setValue("INPUT",0); setValue(legacy.load() ? "OUTPUT":"OUT_DB",0);
    setValue("INTENSITY",100); setValue("EQ_IN",1);
    parameters.copyState(); history.beginNewTransaction();
}
ValueTree Processor::snapshot()
{
    const ScopedLock lock(stateLock);
    ValueTree tree("Slot"); tree.setProperty("legacy",legacy.load(),nullptr);
    tree.addChild(parameters.copyState(),-1,nullptr);
    if (learned.valid)
    {
        ValueTree data("Capture"); data.setProperty("ceiling",learned.ceiling,nullptr);
        for (int i=0;i<(int)ahm::bins;++i) data.setProperty("p"+String(i),learned.power[(size_t)i],nullptr);
        tree.addChild(data,-1,nullptr);
    }
    return tree;
}
void Processor::restore(const ValueTree& tree)
{
    const ScopedLock lock(stateLock);
    if (!tree.hasType("Slot") || !tree.getChildWithName("PARAMETERS").isValid()) return;
    learn(false); audition=false; learned={};
    legacy.store((bool)tree.getProperty("legacy",false));
    parameters.replaceState(tree.getChildWithName("PARAMETERS").createCopy());
    const auto data=tree.getChildWithName("Capture");
    if (data.isValid())
    {
        learned.ceiling=(double)data.getProperty("ceiling",20000.);
        learned.valid=std::isfinite(learned.ceiling) && learned.ceiling>=1000 && learned.ceiling<=768000;
        for (int i=0;i<(int)ahm::bins;++i)
        {
            const double power=(double)data.getProperty("p"+String(i),-1.);
            if (!std::isfinite(power) || power<0) learned.valid=false;
            learned.power[(size_t)i]=power;
        }
    }
    updateRecommendation(false);
}
void Processor::selectSlot(int next)
{
    const ScopedLock lock(stateLock);
    if (next<0 || next>1 || next==slot()) return;
    slots[slot()]=snapshot();
    if (!slots[next].isValid()) slots[next]=slots[slot()].createCopy();
    activeSlot=next; restore(slots[next]);
}
void Processor::copySlot() { const ScopedLock lock(stateLock); slots[1-slot()]=snapshot(); }
void Processor::factory(int index)
{
    const ScopedLock lock(stateLock);
    learn(false); audition=false; learned={}; legacy=false;
    history.beginNewTransaction("Factory preset");
    for (auto* base:getParameters())
        if (auto* p=dynamic_cast<RangedAudioParameter*>(base)) setValue(p->getParameterID(),p->convertFrom0to1(p->getDefaultValue()));
    if (index==1) { setValue("PROFILE",3); setValue("STYLE",2); setValue("HF_GAIN",1.5f); setValue("LMF_GAIN",-1.5f); }
    if (index==2) { setValue("PROFILE",7); setValue("BLACK",1); setValue("LF_GAIN",2); setValue("HMF_GAIN",1); }
    if (index==3) { setValue("STYLE",1); setValue("LF_GAIN",1); setValue("HF_GAIN",-1); }
    parameters.copyState(); history.beginNewTransaction(); updateRecommendation(false);
}
void Processor::getStateInformation(MemoryBlock& dest)
{
    const ScopedLock lock(stateLock);
    ValueTree root("AnalogHMAutoEQ"); root.setProperty("active",slot(),nullptr);
    root.addChild(snapshot(),-1,nullptr);
    if (slots[1-slot()].isValid()) root.addChild(slots[1-slot()].createCopy(),-1,nullptr);
    if (auto xml=root.createXml()) copyXmlToBinary(*xml,dest);
}
void Processor::setStateInformation(const void* bytes,int size)
{
    auto xml=getXmlFromBinary(bytes,size);
    if (!xml) return;
    const ScopedLock lock(stateLock);
    auto root=ValueTree::fromXml(*xml);
    if (root.hasType("PARAMETERS"))
    {
        // Version 0.1 always had both pass filters engaged.
        ValueTree migrated("Slot"); migrated.setProperty("legacy",true,nullptr);
        auto defaults=parameters.copyState();
        for (auto node:defaults)
        {
            const String id=node["id"].toString();
            auto old=root.getChildWithProperty("id",id);
            if (old.isValid()) node.setProperty("value",old["value"],nullptr);
            else if (auto* param=parameters.getParameter(id))
                node.setProperty("value",(id=="HP_ON" || id=="LP_ON") ? 1.f : param->convertFrom0to1(param->getDefaultValue()),nullptr);
        }
        migrated.addChild(defaults,-1,nullptr); activeSlot=0; slots[1]={}; restore(migrated);
    }
    else if (root.hasType("AnalogHMAutoEQ") && root.getChild(0).hasType("Slot"))
    {
        activeSlot=jlimit(0,1,(int)root.getProperty("active",0));
        slots[1-slot()]=root.getChild(1).createCopy(); restore(root.getChild(0));
    }
    history.clearUndoHistory();
}
AudioProcessorEditor* Processor::createEditor() { return new AnalogHMAutoEQAudioProcessorEditor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
