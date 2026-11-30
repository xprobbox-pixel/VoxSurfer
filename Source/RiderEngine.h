#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace voxsurfer {
// Independent implementation. Shipped resource constants inform the detector;
// no proprietary code, images or DSP are included.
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
        hp = static_cast<float>(std::exp(-2.0 * 3.141592653589793 * 100.0 / sampleRate));
        lp = static_cast<float>(1.0 - std::exp(-2.0 * 3.141592653589793 * 6500.0 / sampleRate));
        rmsAttack = coefficient(10); rmsRelease = coefficient(1009);
        musicAttack = coefficient(105); musicRelease = coefficient(2013);
        slowRide = coefficient(180); fastRide = coefficient(35);
        downRide = coefficient(110); park = coefficient(1205); trim = coefficient(10);
        baselineCoeff = coefficient(5000); reset();
    }
    void reset() noexcept {
        xPrev = {}; hState = {}; lState = {}; vocalPower = musicPower = 0;
        rideDb = outDb = desired = 0; musicBaseline = -21; musicReady = false;
        hang = 0; tick = 0; meter = {};
    }
    void process(float* const* audio, int channels, int samples,
                 const float* const* sidechain, int sideChannels, const Settings& s) noexcept {
        if (channels < 1 || channels > 2 || samples < 1) return;
        const auto low = std::clamp(std::min(s.minimum, s.maximum - 1.0f), -12.0f, 11.0f);
        const auto high = std::clamp(std::max(s.maximum, low + 1.0f), -11.0f, 12.0f);
        const auto idle = std::clamp(s.idle, low, high);
        float peakIn = 0, peakOut = 0;
        bool clipped = false;
        for (int i = 0; i < samples; ++i) {
            float power = 0, music = 0;
            for (int ch = 0; ch < channels; ++ch) {
                const auto index = static_cast<size_t>(ch);
                auto x = std::isfinite(audio[ch][i]) ? audio[ch][i] : 0.0f;
                audio[ch][i] = x;
                peakIn = std::max(peakIn, std::abs(x));
                const auto h = hp * (hState[index] + x - xPrev[index]);
                xPrev[index] = x; hState[index] = h;
                lState[index] += lp * (h - lState[index]);
                power = std::max(power, lState[index] * lState[index]);
            }
            for (int ch = 0; ch < sideChannels; ++ch) {
                const auto x = sidechain[ch][i];
                if (std::isfinite(x)) music = std::max(music, x * x);
            }
            vocalPower = follow(vocalPower, power, rmsAttack, rmsRelease);
            musicPower = follow(musicPower, music, musicAttack, musicRelease);
            if (--tick <= 0) {
                tick = 32;
                const auto level = 10.0f * std::log10(std::max(vocalPower, 1.0e-20f));
                const auto musicLevel = 10.0f * std::log10(std::max(musicPower, 1.0e-20f));
                const auto threshold = std::clamp(s.spill - s.vocalSensitivity, -72.0f, -12.0f);
                if (level > threshold) hang = static_cast<int>(sampleRate * 0.05);
                meter.active = hang > 0;
                float offset = 0;
                if (sideChannels > 0 && musicLevel > -60) {
                    if (!musicReady) { musicBaseline = musicLevel; musicReady = true; }
                    offset = std::clamp(musicLevel - musicBaseline, -12.0f, 12.0f)
                           * std::clamp((s.musicSensitivity + 12.0f) / 24.0f, 0.0f, 1.0f);
                }
                desired = meter.active ? std::clamp(s.target + offset - level, low, high) : idle;
                meter.music = musicLevel;
            }
            if (hang > 0) --hang;
            if (musicReady && musicPower > 1.0e-6f)
                musicBaseline += (1 - baselineCoeff) * (meter.music - musicBaseline);
            const auto requested = s.read || s.manual ? std::clamp(s.manualGain, -12.0f, 12.0f) : desired;
            const auto response = s.read || s.manual ? trim : (!meter.active ? park : (s.fast ? fastRide : (requested < rideDb ? downRide : slowRide)));
            rideDb = response * rideDb + (1 - response) * requested;
            outDb = trim * outDb + (1 - trim) * (s.bypass ? 0.0f : rideDb + s.output);
            const auto multiplier = gain(outDb);
            for (int ch = 0; ch < channels; ++ch) {
                // Bypass is sample-transparent. Active path is intentionally not a limiter.
                if (!s.bypass) audio[ch][i] *= multiplier;
                peakOut = std::max(peakOut, std::abs(audio[ch][i]));
                clipped = clipped || std::abs(audio[ch][i]) >= 1;
            }
        }
        meter.ride = rideDb; meter.input = db(peakIn); meter.output = db(peakOut); meter.clip = clipped;
    }
    const Meter& meters() const noexcept { return meter; }
private:
    float coefficient(double ms) const noexcept { return static_cast<float>(std::exp(-1.0 / (sampleRate * ms * .001))); }
    static float follow(float old, float value, float attack, float release) noexcept {
        const auto c = value > old ? attack : release; return c * old + (1 - c) * value;
    }
    double sampleRate = 48000;
    float hp = 0, lp = 0, rmsAttack = 0, rmsRelease = 0, musicAttack = 0, musicRelease = 0;
    float slowRide = 0, fastRide = 0, downRide = 0, park = 0, trim = 0, baselineCoeff = 0;
    std::array<float, 2> xPrev{}, hState{}, lState{};
    float vocalPower = 0, musicPower = 0, rideDb = 0, outDb = 0, desired = 0, musicBaseline = -21;
    bool musicReady = false;
    int hang = 0, tick = 0;
    Meter meter;
};
}
