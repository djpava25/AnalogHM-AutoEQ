#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>

namespace ahm
{
constexpr double pi = 3.14159265358979323846;
inline double amplitude(double db) { return std::pow(10.0, db / 20.0); }
inline double dbGain(double gain) { return 20.0 * std::log10(std::max(gain, 1.e-12)); }

struct Band
{
    float hz = 1000, db = 0, q = 1;
    bool bell = true, on = true;
    bool operator==(const Band& b) const
    { return hz == b.hz && db == b.db && q == b.q && bell == b.bell && on == b.on; }
};
using Bands = std::array<Band, 4>;
inline Bands flatBands()
{
    return {{{120,0,.7071f,false,true},{500,0,1,true,true},
             {2500,0,1,true,true},{9000,0,.7071f,false,true}}};
}
struct Settings
{
    Bands bands = flatBands();
    float hp = 20, lp = 20000, intensity = 100, input = 0, output = 0;
    bool black = false, eq = true, bypass = false, hpOn = false, lpOn = false, match = false;
    bool operator==(const Settings& s) const
    {
        return bands == s.bands && hp == s.hp && lp == s.lp && intensity == s.intensity
            && input == s.input && output == s.output && black == s.black && eq == s.eq
            && bypass == s.bypass && hpOn == s.hpOn && lpOn == s.lpOn && match == s.match;
    }
};

struct Coeff
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    static Coeff normalized(double b0, double b1, double b2, double a0, double a1, double a2)
    { return {b0/a0,b1/a0,b2/a0,a1/a0,a2/a0}; }
    double magnitude(std::complex<double> z) const
    { return std::abs((b0 + z*(b1 + z*b2)) / (1.0 + z*(a1 + z*a2))); }
};
struct Delay
{
    double z1 = 0, z2 = 0;
    double tick(double x, const Coeff& c)
    {
        const double y = c.b0*x + z1;
        z1 = c.b1*x - c.a1*y + z2;
        z2 = c.b2*x - c.a2*y;
        return y;
    }
};
enum class Shape { peak, lowShelf, highShelf, highPass, lowPass, firstHighPass, bandPass };
inline Coeff design(Shape shape, double sr, double hz, double q, double db = 0)
{
    const double w = 2*pi*std::clamp(hz, 5.0, sr*.475)/sr;
    const double c = std::cos(w), s = std::sin(w), alpha = s/(2*q);
    const double a = amplitude(db*.5);
    const double t = std::sqrt(2*a)*s;
    switch (shape)
    {
        case Shape::peak: return Coeff::normalized(1+alpha*a,-2*c,1-alpha*a,1+alpha/a,-2*c,1-alpha/a);
        case Shape::lowShelf:
            return Coeff::normalized(a*((a+1)-(a-1)*c+t),2*a*((a-1)-(a+1)*c),a*((a+1)-(a-1)*c-t),
                                     (a+1)+(a-1)*c+t,-2*((a-1)+(a+1)*c),(a+1)+(a-1)*c-t);
        case Shape::highShelf:
            return Coeff::normalized(a*((a+1)+(a-1)*c+t),-2*a*((a-1)+(a+1)*c),a*((a+1)+(a-1)*c-t),
                                     (a+1)-(a-1)*c+t,2*((a-1)-(a+1)*c),(a+1)-(a-1)*c-t);
        case Shape::highPass: return Coeff::normalized((1+c)/2,-(1+c),(1+c)/2,1+alpha,-2*c,1-alpha);
        case Shape::lowPass: return Coeff::normalized((1-c)/2,1-c,(1-c)/2,1+alpha,-2*c,1-alpha);
        case Shape::firstHighPass:
        {
            const double k = std::tan(w*.5);
            return Coeff::normalized(1,-1,0,1+k,k-1,0);
        }
        case Shape::bandPass: return Coeff::normalized(alpha,0,-alpha,1+alpha,-2*c,1-alpha);
    }
    return {};
}

struct Transfer
{
    std::array<Coeff,7> stages {};
    double input = 1, output = 1;
    Transfer() = default;
    Transfer(const Settings& s, double rate)
    {
        if (s.bypass) return;
        input = amplitude(s.input); output = amplitude(s.output);
        if (s.hpOn) stages[0] = design(Shape::highPass,rate,s.hp,s.black ? 1.0 : std::sqrt(.5));
        if (s.hpOn && s.black) stages[1] = design(Shape::firstHighPass,rate,s.hp,1);
        if (s.lpOn) stages[6] = design(Shape::lowPass,rate,s.lp,std::sqrt(.5));
        if (!s.eq) return;
        for (size_t i=0; i<s.bands.size(); ++i)
        {
            const auto& b = s.bands[i];
            const double gain = b.db*s.intensity*.01;
            if (!b.on || gain == 0) continue;
            auto shape = Shape::peak;
            if (!b.bell && i == 0) shape = Shape::lowShelf;
            if (!b.bell && i == 3) shape = Shape::highShelf;
            // Two original voicings. Brown widens small mid-band moves.
            const double q = b.q * (s.black ? 1.0 : .72 + .28*std::min(1.0,std::abs(gain)/12));
            stages[i+2] = design(shape,rate,b.hz,q,gain);
        }
    }
    double magnitude(double hz, double rate) const
    {
        const auto z = std::polar(1.0,-2*pi*hz/rate);
        double gain = 1;
        for (const auto& stage : stages) gain *= stage.magnitude(z);
        return gain;
    }
};
class Engine
{
    struct Chain
    {
        Settings settings;
        Transfer transfer;
        std::array<std::array<Delay,7>,2> delay {};
        double tick(double input, int ch)
        {
            double y = input * transfer.input;
            for (size_t i=0; i<transfer.stages.size(); ++i)
                y = delay[(size_t)ch][i].tick(y,transfer.stages[i]);
            return y * transfer.output;
        }
    };
    std::array<Chain,2> chain {};
    int active = 0, remaining = 0, fade = 1;
    double rate = 48000, envelope = 0, slew = 0, dryPower = 0, wetPower = 0, correction = 1;
public:
    void prepare(double sr, const Settings& s)
    {
        rate = sr; fade = std::max(2,(int)(sr*.008));
        envelope = 1-std::exp(-1/(sr*.6)); slew = 1-std::exp(-1/(sr*.15));
        remaining = 0; active = 0; dryPower = wetPower = 0; correction = 1;
        chain = {}; chain[0].settings = s; chain[0].transfer = Transfer(s,sr);
    }
    void configure(const Settings& s)
    {
        if (remaining || s == chain[(size_t)active].settings) return;
        auto& next = chain[(size_t)(1-active)];
        next.settings = s; next.transfer = Transfer(s,rate);
        // Keep state only in unchanged stages. The crossfade masks topology changes.
        for (size_t i=0;i<next.transfer.stages.size();++i)
        {
            const auto& c = next.transfer.stages[i];
            const auto& old = chain[(size_t)active].transfer.stages[i];
            const bool same = c.b0 == old.b0 && c.b1 == old.b1 && c.b2 == old.b2 && c.a1 == old.a1 && c.a2 == old.a2;
            for (size_t ch=0;ch<2;++ch) next.delay[ch][i] = same ? chain[(size_t)active].delay[ch][i] : Delay{};
        }
        remaining = fade;
    }
    void frame(float* left, float* right)
    {
        const double blend = remaining ? 1.0 - (double)remaining/fade : 0.0;
        double dry = 0, wet = 0;
        auto& current = chain[(size_t)active];
        for (int ch=0; ch<(right ? 2 : 1); ++ch)
        {
            auto& sample = ch ? *right : *left;
            const double x = sample;
            double y = current.tick(x,ch);
            if (remaining) y += blend * (chain[(size_t)(1-active)].tick(x,ch)-y);
            dry += x*x; wet += y*y;
            sample = (float)y;
        }
        dryPower += envelope*(dry-dryPower); wetPower += envelope*(wet-wetPower);
        const auto& s = remaining ? chain[(size_t)(1-active)].settings : current.settings;
        double target = 1;
        if (s.match && !s.bypass && dryPower > 1.e-10 && wetPower > 1.e-10)
            target = std::clamp(std::sqrt(dryPower/wetPower),.354813,2.818383);
        correction += slew*(target-correction);
        const double applied = current.settings.bypass && !remaining ? 1.0 : correction;
        *left *= (float)applied;
        if (right) *right *= (float)applied;
        if (remaining && --remaining == 0) active = 1-active;
    }
};
}
