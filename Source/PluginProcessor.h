#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "RiderEngine.h"

class VoxSurferProcessor final : public juce::AudioProcessor, private juce::Timer {
public:
    VoxSurferProcessor();
    ~VoxSurferProcessor() override;
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "VoxSurfer"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 4; }
    int getCurrentProgram() override { return currentProgram.load(); }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int) override;
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override;
    juce::AudioProcessorValueTreeState parameters;
    std::atomic<float> inputDb{-100}, outputDb{-100}, musicDb{-100}, rideDb{0};
    std::atomic<bool> active{false}, clip{false}, touching{false}, sidechainConnected{false};
    std::atomic<int> editorWidth{960}, editorHeight{680};
    float value(const char* id) const {
        for (size_t i=0;i<parameterIds.size();++i)
            if (std::strcmp(id,parameterIds[i])==0) return rawParameters[i]->load();
        return 0;
    }
    void set(const char* id, float value);
    void beginManualRide();
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void timerCallback() override;
    voxsurfer::RiderEngine engine;
    inline static constexpr std::array<const char*,12> parameterIds{
        "target","vocal","music","minimum","maximum","idle","rider","output","spill","fast","bypass","automation"};
    std::array<std::atomic<float>*,12> rawParameters{};
    std::atomic<bool> playing{false}, offline{false};
    std::atomic<int> currentProgram{0};
    bool writingGesture = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VoxSurferProcessor)
};
