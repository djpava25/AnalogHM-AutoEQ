#pragma once
#include "Equalizer.h"
#include <cstdint>
#include <limits>

namespace ahm
{
constexpr size_t bins = 28;
using Spectrum = std::array<double,bins>;
inline double centre(size_t i) { return 32.0*std::exp2((double)i/3); }
struct Capture { Spectrum power {}; double ceiling = 20000; bool valid = false; };

// Constant fractional bandwidth keeps octave energies comparable. Sum channel
// powers independently so a wide, anti-phase source does not disappear.
class Analyser
{
    std::array<Coeff,bins> coeff {};
    std::array<std::array<Delay,bins>,2> filters {};
    Spectrum framePower {}, total {};
    bool learning = false;
    int frameSize = 1, pos = 0;
    int64_t goal = 1, collected = 0;
    double frameLevel = 0, ceiling = 20000;
public:
    Spectrum live {};
    void prepare(double sr)
    {
        frameSize = std::max(1,(int)std::round(sr*.02));
        goal = (int64_t)std::round(sr*10);
        ceiling = sr*.475;
        for (size_t i=0;i<bins;++i) coeff[i] = design(Shape::bandPass,sr,centre(i),4.3);
        filters = {}; live = {}; clearFrame(); cancel();
    }
    void begin() { clearFrame(); collected = 0; total = {}; learning = true; }
    void cancel() { learning = false; collected = 0; }
    bool running() const { return learning; }
    float progress() const { return (float)((double)collected/(double)goal); }
    void clearFrame() { pos = 0; framePower = {}; frameLevel = 0; }
    bool feed(double l, double r, int channels, Capture& completed)
    {
        const double weight = 1.0/channels;
        frameLevel += (l*l + (channels==2 ? r*r : 0))*weight;
        for (size_t i=0; i<bins; ++i)
        {
            const double a = filters[0][i].tick(l,coeff[i]);
            const double b = channels==2 ? filters[1][i].tick(r,coeff[i]) : 0;
            framePower[i] += (a*a + b*b)*weight;
        }
        if (++pos < frameSize) return false;
        const bool signal = frameLevel/frameSize > 1.e-9;
        for (size_t i=0;i<bins;++i)
        {
            const double power = centre(i) <= ceiling ? framePower[i]/frameSize : 0;
            live[i] += .17*(power-live[i]);
            if (learning && signal) total[i] += power*frameSize;
        }
        clearFrame();
        if (learning && signal && (collected += frameSize) >= goal)
        {
            for (size_t i=0;i<bins;++i) completed.power[i] = total[i]/(double)collected;
            completed.ceiling = ceiling; completed.valid = true; learning = false;
            return true;
        }
        return false;
    }
};

inline Bands recommend(const Capture& capture, int profile, int style, bool black)
{
    Bands result = flatBands();
    if (!capture.valid) return result;
    // Desired relative octave energies, from sub to air, for each instrument family.
    static constexpr double profiles[][6] = {
        {-4,0,0,-2,-4,-9}, {2,3,-9,-12,-7,-17}, {-14,-3,1,0,-2,-8},
        {-18,-6,1,0,-3,-10}, {0,3,-1,-7,-13,-20}, {-16,-4,2,1,-5,-14},
        {-8,-1,1,-1,-5,-11}, {-3,1,0,-2,-3,-8}
    };
    const auto& target = profiles[std::clamp(profile,0,7)];
    Spectrum wanted {}, weight {}, residual {};
    const double peak = *std::max_element(capture.power.begin(),capture.power.end());
    if (peak < 1.e-14) return result;
    double sumW = 0, mean = 0;
    for (size_t i=0;i<bins;++i)
    {
        const double pos = 5.0*i/(bins-1);
        const int section = std::min(4,(int)pos);
        double tonal = target[section]+(target[section+1]-target[section])*(pos-section);
        if (style != 0) tonal += (style==1 ? -.85 : .85)*((double)i/3-4.5);
        const double level = 10*std::log10(std::max(1.e-16,capture.power[i])/peak);
        weight[i] = centre(i) < capture.ceiling ? std::clamp((level+38)/20.0,0.0,1.0) : 0;
        wanted[i] = tonal-level;
        sumW += weight[i]; mean += wanted[i]*weight[i];
    }
    if (sumW < 2) return result;
    for (size_t i=0;i<bins;++i) residual[i] = std::clamp(.58*(wanted[i]-mean/sumW),-6.0,6.0);
    constexpr double lo[] = {30,200,600,1500}, hi[] = {450,2500,7000,16000};
    const double sr = capture.ceiling/.475;
    for (size_t band=0;band<4;++band)
    {
        double best = 0; Band chosen = result[band]; Spectrum chosenDelta {};
        const bool edge = band==0 || band==3;
        for (int f=0;f<9;++f) for (int width=0;width<(edge ? 2 : 3);++width)
        {
            const double hz = lo[band]*std::pow(hi[band]/lo[band],f/8.0);
            if (hz >= capture.ceiling) continue;
            const bool bell = !edge || width==1;
            const double q = edge ? .7071 : (.58 + .48*width);
            const auto shape = bell ? Shape::peak : (band==0 ? Shape::lowShelf : Shape::highShelf);
            const auto footprint = design(shape,sr,hz,q*(black ? 1.0 : .8),3);
            Spectrum unit {};
            double cross = 0, norm = .8;
            for (size_t i=0;i<bins;++i)
            {
                const auto z = std::polar(1.,-2*pi*std::min(capture.ceiling,centre(i))/sr);
                unit[i] = dbGain(footprint.magnitude(z))/3;
                cross += weight[i]*unit[i]*residual[i]; norm += weight[i]*unit[i]*unit[i];
            }
            const double gain = std::round(10*std::clamp(cross/norm,-5.0,5.0))/10;
            const double improvement = 2*gain*cross-gain*gain*norm;
            if (improvement <= best || std::abs(gain)<.3) continue;
            best = improvement; chosen = {(float)std::round(hz),(float)gain,(float)q,bell,true};
            for (size_t i=0;i<bins;++i) chosenDelta[i] = gain*unit[i];
        }
        result[band] = chosen;
        for (size_t i=0;i<bins;++i) residual[i] -= chosenDelta[i];
    }
    return result;
}
}
