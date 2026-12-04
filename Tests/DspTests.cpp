#include "../Source/Analysis.h"
#include <cstdlib>
#include <iostream>
#include <random>
#include <string>
using namespace ahm;
static void require(bool pass,const std::string& name)
{
    if (!pass) {std::cerr<<"FAILED: "<<name<<'\n';std::exit(1);}
    std::cout<<"PASS: "<<name<<'\n';
}
static double measured(const Settings& s,double sr,double hz)
{
    Engine engine;engine.prepare(sr,s);
    double dry=0,wet=0;
    for(int i=0;i<(int)sr;++i)
    {
        float x=(float)(.125*std::sin(2*pi*hz*i/sr)),y=x;
        engine.frame(&y,nullptr);
        if(i>(int)sr/2){dry+=x*x;wet+=y*y;}
    }
    return 10*std::log10(wet/dry);
}
int main()
{
    Settings s;
    require(std::abs(measured(s,48000,80))<.00001,"default passes signal at unity");
    s.bands[1].hz=700;s.bands[1].db=12;
    require(std::abs(measured(s,48000,700)-12)<.03,"mid boost at centre");
    s.intensity=0;require(std::abs(measured(s,44100,700))<.00001,"zero intensity is flat");
    s.intensity=200;require(std::abs(measured(s,48000,700)-24)<.04,"double intensity");
    s.eq=false;s.hpOn=true;s.hp=500;
    double brown=measured(s,48000,50)-measured(s,48000,100);
    s.black=true;double black=measured(s,48000,50)-measured(s,48000,100);
    require(std::abs(brown+12)<.15 && std::abs(black+18)<.17,"12/18 dB per octave high-pass independent of EQ in");
    s={};s.lp=500;s.lpOn=true;
    require(std::abs(measured(s,96000,4000)-measured(s,96000,2000)+12)<.3,"12 dB per octave low-pass");
    s={};s.bands[0].db=8;s.bands[0].hz=250;
    const auto shelf=measured(s,48000,35);s.bands[0].bell=true;
    require(shelf>7.8 && measured(s,48000,35)<1.2,"shelf and bell have distinct shapes");
    s.input=36;s.output=-12;s.bypass=true;
    require(std::abs(measured(s,32000,290))<.00001,"global bypass skips trims and filters");
    s={};s.output=6;s.match=true;
    require(std::abs(measured(s,48000,600))<.15,"level match cancels a 6 dB trim");
    for(double sr:{32000.,44100.,48000.,96000.,192000.})
    {
        Engine engine;engine.prepare(sr,{});s={};s.hpOn=s.lpOn=true;s.hp=3000;s.lp=350;
        s.black=true;s.bands[3].db=15;s.bands[3].hz=16000;s.intensity=200;
        bool ok=true;
        for(int i=0;i<10000;++i)
        {
            if(i%97==0){s.bypass=!s.bypass;engine.configure(s);}
            float l=(float)(.2*std::sin(i*.031)),r=-l;engine.frame(&l,&r);
            ok=ok && std::isfinite(l) && std::abs(l+r)<1.e-6 && std::abs(l)<2;
        }
        require(ok,"finite output and stereo symmetry at "+std::to_string((int)sr)+" Hz");
    }
    Analyser a;a.prepare(32000);a.begin();Capture c;
    for(int i=0;i<32000;++i)a.feed(0,0,2,c);
    require(a.progress()==0 && !c.valid,"silence does not consume the capture");
    std::mt19937 random(561);std::uniform_real_distribution<double> noise(-.02,.02);
    for(int i=0;i<320000;++i)
    {
        double x=.18*std::sin(2*pi*330*i/32000)+noise(random);
        a.feed(x,-x,2,c);
        if(i==319998)require(!c.valid,"ten complete seconds required");
    }
    require(c.valid && !a.running(),"phase-inverted stereo is analysed");
    auto neutral=recommend(c,3,0,false),bright=recommend(c,3,2,false),kick=recommend(c,1,0,false);
    require(!(neutral==bright) && !(neutral==kick),"style and source change the stored suggestion");
    s={};s.bands=neutral;
    require(dbGain(Transfer(s,32000).magnitude(330,32000))<-.5,"a prominent vocal resonance is attenuated");
    bool bounded=true;for(auto& b:neutral)bounded=bounded && std::abs(b.db)<=5 && b.hz>0 && b.q>0;
    require(bounded,"automatic corrections stay within 5 dB per band");
}
