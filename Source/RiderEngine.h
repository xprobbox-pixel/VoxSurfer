#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace voxsurfer {
// Original implementation of the equations recovered from the installed reference.
// See docs/KERNEL_ANALYSIS.md for observations, differences and validation limits.
struct Settings {
    float target = -21.0f, vocalSensitivity = 0.0f, musicSensitivity = 0.0f;
    float minimum = -6.0f, maximum = 6.0f, idle = 0.0f, output = 0.0f;
    float spill = -48.0f, manualGain = 0.0f;
    bool fast = false, manual = false, read = false, bypass = false;
};
struct Meter { float input = -100.0f, output = -100.0f, music = -100.0f, ride = 0.0f; bool active = false, clip = false; };

class RiderEngine {
public:
    static float db(float x) noexcept { return 20.0f * std::log10(std::max(x, 1.0e-10f)); }
    static float gain(float d) noexcept { return std::pow(10.0f, d / 20.0f); }
    void prepare(double rate) noexcept {
        sampleRate = std::max(8000.0, rate);
        lowShelf = shelf(100, -9, true); highShelf = shelf(6500, -3, false);
        vadCoefficient = coefficient(.01);
        vocalAttackSlow = square(2-coefficient(50)); vocalAttackFast = square(2-coefficient(10));
        vocalRelease = square(coefficient(1009)); musicAttack = square(2-coefficient(105));
        musicRelease = square(coefficient(2013)); hold = square(coefficient(5000));
        rideDownSlow = coefficient(.55); rideDownFast = coefficient(.35); rideUp = 1/coefficient(1000);
        parkDown = coefficient(1205); parkUp = 1/parkDown;
        trimDown = coefficient(10); trimUp = coefficient(50); manualCoefficient = coefficient(5);
        reset();
    }
    void reset() noexcept {
        vocalFilters = {}; musicFilters = {};
        vocalEnvelope = musicEnvelope = bias; vadPower = vadResidual = 0;
        internalGain = outputGain = 1; outputResidual = 0; activity = -1; inactiveSamples = 0; meter = {};
    }
    void process(float* const* audio, int channels, int samples,
                 const float* const* sidechain, int sideChannels, const Settings& s) noexcept {
        if (channels < 1 || channels > 2 || samples < 1) return;
        const auto low = std::clamp(std::min(s.minimum, s.maximum-1), -12.0f, 11.0f);
        const auto high = std::clamp(std::max(s.maximum, low+1), -11.0f, 12.0f);
        const float offset = .5f*gain(low), lower = offset, upper = gain(high)-offset;
        const float parked = gain(std::clamp(s.idle,low,high))-offset;
        const float targetPower = square(gain(s.target));
        const float musicWeight = sideChannels>0 && s.musicSensitivity> -12.1f ? .1f*square(gain(s.musicSensitivity)) : 0;
        const float vadRelative = square(gain(-14-s.vocalSensitivity));
        const float spillPower = s.spill> -48 ? square(gain(s.spill)) : 0;
        const float attack = s.fast ? vocalAttackFast : vocalAttackSlow;
        const float down = s.fast ? rideDownFast : rideDownSlow;
        const int parkDelay = static_cast<int>(sampleRate*(s.fast ? .05 : .5)+.5);
        const float activityStep = static_cast<float>(2/(sampleRate*.05));
        const bool manual = s.manual || s.read;
        const float userGain = gain(std::clamp(s.manualGain,-12.0f,12.0f))-offset;
        const float requestedOutput = gain(s.output);
        float peakIn = 0, peakOut = 0;
        bool clipped = false;
        for (int i=0;i<samples;++i) {
            float vocal = 0, music = 0;
            for (int ch=0;ch<channels;++ch) {
                const float x = std::isfinite(audio[ch][i]) ? audio[ch][i] : 0;
                audio[ch][i]=x; peakIn=std::max(peakIn,std::abs(x));
                vocal += x/static_cast<float>(channels);
            }
            if (sidechain && sideChannels>0)
                for(int ch=0;ch<sideChannels;++ch)
                    if(std::isfinite(sidechain[ch][i])) music += sidechain[ch][i]/static_cast<float>(sideChannels);
            // Stereo detection follows the reference's arithmetic sum, including cancellation.
            vocal = filter(filter(std::clamp(vocal,-1.e10f,1.e10f),lowShelf,vocalFilters[0]),highShelf,vocalFilters[1]);
            music = filter(filter(std::clamp(music,-1.e10f,1.e10f),lowShelf,musicFilters[0]),highShelf,musicFilters[1]);
            const float vocalPower = vocal*vocal, musicPower = music*music;
            const double v = static_cast<double>(vocalPower)+static_cast<double>(vadCoefficient)*(vadPower-vocalPower)+vadResidual;
            vadPower=static_cast<float>(v); vadResidual=static_cast<float>(v-vadPower);
            const bool detected = !s.read && vadPower>spillPower+vadRelative*vocalEnvelope;
            if(detected) activity=1;
            activity=std::max(-1.f,activity-activityStep);
            vocalEnvelope *= vocalPower+bias>vocalEnvelope ? attack : (detected ? vocalRelease : hold);
            musicEnvelope *= musicPower+bias>musicEnvelope ? musicAttack : (musicPower>musicEnvelope*.125f ? musicRelease : hold);
            if(manual) {
                internalGain = userGain + manualCoefficient*(internalGain-userGain);
                inactiveSamples=0;
            } else {
                // The reference stores a shifted linear gain. It uses a ratio feedback
                // controller bounded by per-sample slew factors, rather than a compressor.
                internalGain=std::clamp(internalGain,lower,upper);
                float ratio = 1;
                if(detected) {
                    inactiveSamples=0;
                    ratio=std::clamp((targetPower+musicWeight*musicEnvelope)
                                     /(vocalEnvelope*internalGain*internalGain),down,rideUp);
                } else {
                    inactiveSamples=std::min(inactiveSamples+1,parkDelay);
                    if(inactiveSamples>=parkDelay) ratio=std::clamp(parked/internalGain,parkDown,parkUp);
                }
                internalGain=std::clamp(internalGain*ratio,lower,upper);
            }
            const float trimCoefficient=requestedOutput>outputGain ? trimUp : trimDown;
            const double trim = static_cast<double>(requestedOutput)+static_cast<double>(trimCoefficient)*(outputGain-requestedOutput)+outputResidual;
            outputGain=static_cast<float>(trim); outputResidual=static_cast<float>(trim-outputGain);
            const float multiplier=(internalGain+offset)*outputGain;
            for(int ch=0;ch<channels;++ch) {
                if(!s.bypass) {
                    const float output=audio[ch][i]*multiplier;
                    audio[ch][i]=std::isfinite(output)?output:0;
                }
                peakOut=std::max(peakOut,std::abs(audio[ch][i])); clipped=clipped || std::abs(audio[ch][i])>=1;
            }
        }
        meter.ride=db(internalGain+offset); meter.input=db(peakIn); meter.output=db(peakOut);
        meter.music=10*std::log10(std::max(musicEnvelope,1.e-20f)); meter.active=activity>0; meter.clip=clipped;
    }
    const Meter& meters() const noexcept { return meter; }
private:
    struct Biquad { double b0=1,b1=0,b2=0,a1=0,a2=0; };
    struct History { float x1=0,x2=0,y1=0,y2=0,residual=0; };
    static float square(float x) noexcept { return x*x; }
    float coefficient(double ms) const noexcept { return static_cast<float>(std::pow(.367879441,1/(sampleRate*ms*.001))); }
    Biquad shelf(double frequency,double halfGain,bool low) const noexcept {
        const double a=std::pow(10.0,halfGain*.05),z=(a-1)/(a+1),alpha=low ? -z:z;
        const double h=low ? (a-1)*.5:(1-a)*.5,m=(a+1)*.5;
        const double theta=std::min(6.283185307179586*frequency/sampleRate,3.14159259075794);
        const double pole=(alpha-std::cos(theta))/(1-alpha*std::cos(theta)+std::sqrt(1-alpha*alpha)*std::sin(theta));
        const double b0=m+pole*h,b1=h+pole*m;
        // Match the reference's float coefficient storage before its doubled recurrence.
        auto coefficient=[](double v){return 2*static_cast<double>(static_cast<float>(v*.5));};
        return {coefficient(b0*b0),coefficient(2*b0*b1),coefficient(b1*b1),coefficient(2*pole),coefficient(pole*pole)};
    }
    static float filter(float x,const Biquad& c,History& h) noexcept {
        const double y=c.b0*x+c.b1*h.x1+c.b2*h.x2-c.a1*h.y1-c.a2*h.y2+h.residual;
        const float result=static_cast<float>(y);
        h.residual=static_cast<float>(y-result);h.x2=h.x1;h.x1=x;h.y2=h.y1;h.y1=result;
        return result;
    }
    static constexpr float bias=0.0000630957344480193f;
    double sampleRate=48000;
    Biquad lowShelf,highShelf;
    std::array<History,2> vocalFilters{},musicFilters{};
    float vadCoefficient=0,vocalAttackSlow=1,vocalAttackFast=1,vocalRelease=1,musicAttack=1,musicRelease=1,hold=1;
    float rideDownSlow=1,rideDownFast=1,rideUp=1,parkDown=1,parkUp=1,trimDown=1,trimUp=1,manualCoefficient=1;
    float vocalEnvelope=bias,musicEnvelope=bias,vadPower=0,vadResidual=0,internalGain=1,outputGain=1,outputResidual=0,activity=-1;
    int inactiveSamples=0;
    Meter meter;
};
}
