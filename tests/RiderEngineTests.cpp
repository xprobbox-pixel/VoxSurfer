#include "RiderEngine.h"
#include <cstring>
#include <functional>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using voxsurfer::RiderEngine;
using voxsurfer::Settings;
using Audio = std::vector<std::vector<float>>;
constexpr double pi = 3.14159265358979323846;

void expect(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}
void near(float actual, float expected, float tolerance, const std::string& message) {
    expect(std::isfinite(actual) && std::abs(actual - expected) <= tolerance,
           message + " (actual " + std::to_string(actual) + ", expected " + std::to_string(expected) + ")");
}
Audio sine(double rate, double seconds, float peakDb, int channels = 1) {
    Audio result(static_cast<std::size_t>(channels), std::vector<float>(static_cast<std::size_t>(rate * seconds)));
    const auto amplitude = RiderEngine::gain(peakDb);
    for (std::size_t i = 0; i < result.front().size(); ++i)
        for (auto& channel : result)
            channel[i] = amplitude * static_cast<float>(std::sin(2 * pi * 1000 * static_cast<double>(i) / rate));
    return result;
}
void process(RiderEngine& engine, Audio& audio, const Settings& settings,
             const std::vector<int>& blocks = { 127 }, const Audio* side = nullptr) {
    expect(!audio.empty() && !blocks.empty(), "Test helper requires channels and blocks");
    std::size_t position = 0, blockIndex = 0;
    while (position < audio.front().size()) {
        const auto count = std::min(static_cast<std::size_t>(blocks[blockIndex++ % blocks.size()]), audio.front().size() - position);
        float* channels[2] = { audio.front().data() + position, nullptr };
        if (audio.size() == 2) channels[1] = audio[1].data() + position;
        const float* sideChannels[2] = { nullptr, nullptr };
        if (side) for (std::size_t ch = 0; ch < side->size(); ++ch) sideChannels[ch] = (*side)[ch].data() + position;
        engine.process(channels, static_cast<int>(audio.size()), static_cast<int>(count),
                       side ? sideChannels : nullptr, side ? static_cast<int>(side->size()) : 0, settings);
        position += count;
    }
}
float endPeakDb(const Audio& audio, double rate) {
    float peak = 0;
    const auto start = audio.front().size() - std::min(audio.front().size(), static_cast<std::size_t>(rate * .1));
    for (std::size_t i = start; i < audio.front().size(); ++i) peak = std::max(peak, std::abs(audio.front()[i]));
    return RiderEngine::db(peak);
}

void silenceDoesNotRunAway() {
    RiderEngine engine; engine.prepare(48000);
    Settings settings;
    Audio audio(2, std::vector<float>(48000 * 12));
    process(engine, audio, settings, { 1, 17, 256, 1024 });
    near(engine.meters().ride, 0, 1e-6f, "Silence must stay parked instead of boosting noise");
    expect(!engine.meters().active, "Silence must not trigger voice detection");
    for (const auto& channel : audio) for (auto sample : channel) expect(sample == 0, "Silence must remain exact zero");
}

void convergesAndRespectsRange() {
    Settings settings; settings.minimum = -12; settings.maximum = 12;
    for (const auto level : { -27.0f, -15.0f }) {
        RiderEngine engine; engine.prepare(48000);
        auto audio = sine(48000, 4, level);
        process(engine, audio, settings);
        near(endPeakDb(audio, 48000), settings.target, 3.0f, "Steady vocal should settle near its shifted reference target");
        expect(level < settings.target ? engine.meters().ride > 4 : engine.meters().ride < -3,
               "Quiet vocals need gain and loud vocals need attenuation");
    }
    settings.minimum = -3; settings.maximum = 4;
    for (const auto level : { -40.0f, -3.0f }) {
        RiderEngine engine; engine.prepare(48000);
        auto audio = sine(48000, 4, level);
        process(engine, audio, settings);
        near(engine.meters().ride, level < settings.target ? 4.0f : -3.0f, .015f,
             "Automatic riding must stop at the configured range boundary");
    }
}

void stereoLinkPreservesImage() {
    for (const auto ratio : { .35f, -1.0f }) {
        RiderEngine engine; engine.prepare(48000);
        auto audio = sine(48000, 2, -30, 2);
        for (auto& sample : audio[1]) sample *= ratio;
        process(engine, audio, Settings{}, { 7, 63, 511 });
        if (ratio > 0) expect(engine.meters().ride > 3, "In-phase stereo should trigger the detector");
        else {
            expect(!engine.meters().active, "The reference detector averages channels, so opposite phase cancels");
            near(engine.meters().ride, 0, .03f, "Cancelled detector should return to the idle position");
        }
        for (std::size_t i = 0; i < audio[0].size(); ++i)
            near(audio[1][i], audio[0][i] * ratio, 1e-7f, "Stereo must use one shared gain without image shift");
    }
}

void bypassIsSampleTransparent() {
    RiderEngine engine; engine.prepare(48000);
    Settings settings; settings.bypass = true; settings.output = 12;
    auto audio = sine(48000, .7, -12, 2);
    for (std::size_t i = 0; i < audio[1].size(); ++i) audio[1][i] *= (i % 2 == 0 ? -.3f : .7f);
    audio[0][3] = -0.0f;
    const auto original = audio;
    process(engine, audio, settings);
    for (std::size_t ch = 0; ch < audio.size(); ++ch)
        expect(std::memcmp(audio[ch].data(), original[ch].data(), audio[ch].size() * sizeof(float)) == 0,
               "Bypass must preserve every finite input sample bit for bit");
}

void manualAndReadFollowTheHost() {
    for (const bool read : { false, true }) {
        RiderEngine engine; engine.prepare(48000);
        Settings settings; settings.read = read; settings.manual = !read;
        settings.manualGain = -3; settings.output = 2; settings.target = -42;
        settings.minimum = 2; settings.maximum = 4;
        auto audio = sine(48000, 1, -18);
        process(engine, audio, settings);
        near(engine.meters().ride, -3, .005f, "Manual and Read must ignore detector target and automatic range");
        near(endPeakDb(audio, 48000), -19, .015f, "Output trim must follow manual or host gain");
    }
}

void idleReturnsToPark() {
    RiderEngine engine; engine.prepare(48000);
    Settings settings; settings.idle = 2;
    auto vocal = sine(48000, 2, -6);
    process(engine, vocal, settings);
    expect(engine.meters().ride < -5, "Loud signal should first move the rider down");
    Audio silence(1, std::vector<float>(48000 * 16));
    process(engine, silence, settings);
    expect(!engine.meters().active, "Detector should release after the vocal ends");
    near(engine.meters().ride, 2, .025f, "Rider should return smoothly to the chosen idle position");
}

void sidechainTracksMusicChanges() {
    Settings settings; settings.minimum = -12; settings.maximum = 12; settings.musicSensitivity = 12;
    RiderEngine connected, disconnected; connected.prepare(48000); disconnected.prepare(48000);
    auto vocalA = sine(48000, 10, -24), vocalB = vocalA;
    auto music = sine(48000, 10, -30);
    for (std::size_t i = 48000 * 8; i < music.front().size(); ++i) music[0][i] *= RiderEngine::gain(12);
    process(connected, vocalA, settings, { 128 }, &music);
    process(disconnected, vocalB, settings, { 128 });
    expect(connected.meters().ride > disconnected.meters().ride + 2,
           "A louder instrumental sidechain should raise the vocal's relative target");
    settings.musicSensitivity = -12.1f;
    RiderEngine insensitive; insensitive.prepare(48000);
    auto vocalC = sine(48000, 10, -24);
    process(insensitive, vocalC, settings, { 128 }, &music);
    near(insensitive.meters().ride, disconnected.meters().ride, .005f,
         "Minimum music sensitivity should remove sidechain influence");
}

void fastRespondsFaster() {
    RiderEngine slow, fast; slow.prepare(48000); fast.prepare(48000);
    Settings settings; auto slowAudio = sine(48000, .08, -6), fastAudio = slowAudio;
    process(slow, slowAudio, settings);
    settings.fast = true;
    process(fast, fastAudio, settings);
    expect(fast.meters().ride < slow.meters().ride - 4,
           "Fast mode should detect and attenuate a loud onset faster than Slow mode");
}

void sampleRatesAndBlockSizesAreStable() {
    for (const double rate : { 44100, 48000, 96000, 192000 }) {
        Settings settings; settings.minimum = -12; settings.maximum = 12;
        auto reference = sine(rate, 1.2, -26, 2);
        RiderEngine oneBlock; oneBlock.prepare(rate);
        process(oneBlock, reference, settings, { static_cast<int>(reference.front().size()) });
        for (const auto& blocks : std::vector<std::vector<int>> { { 1 }, { 7, 32, 64, 127, 512, 1024 } }) {
            auto chunked = sine(rate, 1.2, -26, 2);
            RiderEngine engine; engine.prepare(rate);
            process(engine, chunked, settings, blocks);
            near(engine.meters().ride, oneBlock.meters().ride, 1e-6f, "Rider state must be independent of host block sizes");
            for (std::size_t i = 0; i < reference.front().size(); ++i)
                near(chunked[0][i], reference[0][i], 1e-7f, "Audio output must be independent of host block sizes");
        }
        near(endPeakDb(reference, rate), settings.target, 1.1f, "Target tracking must remain stable at every supported rate");
    }
}

void invalidAudioCannotPoisonState() {
    RiderEngine engine; engine.prepare(48000);
    auto audio = sine(48000, 1, -24, 2), music = sine(48000, 1, -21, 2);
    audio[0][0] = std::numeric_limits<float>::quiet_NaN();
    audio[1][3] = std::numeric_limits<float>::infinity();
    audio[0][41] = -std::numeric_limits<float>::infinity();
    music[0][4] = std::numeric_limits<float>::quiet_NaN();
    process(engine, audio, Settings{}, { 23, 257 }, &music);
    for (const auto& channel : audio) for (auto sample : channel)
        expect(std::isfinite(sample), "Nonfinite samples must not propagate to audio output");
    const auto& meter = engine.meters();
    expect(std::isfinite(meter.ride) && std::isfinite(meter.input) && std::isfinite(meter.output) && std::isfinite(meter.music),
           "Bad input must not poison the detector or gain state");
    engine.reset();
    auto recovered = sine(48000, 1, -24);
    process(engine, recovered, Settings{});
    expect(engine.meters().active && std::isfinite(engine.meters().ride), "Reset should restore normal tracking");
}
}

int main() {
    const std::vector<std::pair<const char*, std::function<void()>>> tests {
        { "silence and noise protection", silenceDoesNotRunAway },
        { "target tracking and gain limits", convergesAndRespectsRange },
        { "stereo image and anti-phase detection", stereoLinkPreservesImage },
        { "sample-transparent bypass", bypassIsSampleTransparent },
        { "manual and host Read gain", manualAndReadFollowTheHost },
        { "idle parking", idleReturnsToPark },
        { "instrumental sidechain", sidechainTracksMusicChanges },
        { "Fast and Slow response", fastRespondsFaster },
        { "sample rates and host block parity", sampleRatesAndBlockSizesAreStable },
        { "nonfinite input recovery", invalidAudioCannotPoisonState }
    };
    int failures = 0;
    for (const auto& test : tests) {
        try { test.second(); std::cout << "PASS " << test.first << '\n'; }
        catch (const std::exception& error) { ++failures; std::cerr << "FAIL " << test.first << ": " << error.what() << '\n'; }
    }
    std::cout << tests.size() - static_cast<std::size_t>(failures) << '/' << tests.size() << " engine checks passed\n";
    return failures == 0 ? 0 : 1;
}
