#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout VoxSurferProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    auto number = [&](const char* id, const char* name, float min, float max, float initial, float step=.1f) {
        p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id, 1}, name,
            juce::NormalisableRange<float>(min, max, step), initial,
            juce::AudioParameterFloatAttributes().withLabel("dB")));
    };
    number("target", "Target", -42, 0, -21);
    number("vocal", "Vocal sensitivity", -12, 12, 0);
    number("music", "Music sensitivity", -12.1f, 12, 0);
    number("minimum", "Range minimum", -12, 11, -6);
    number("maximum", "Range maximum", -11, 12, 6);
    number("idle", "Idle position", -12, 12, 0);
    number("rider", "Rider fader", -12, 12, 0, .01f);
    number("output", "Output trim", -12, 12, 0);
    number("spill", "Spill threshold", -48, -12, -48);
    p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"fast",1}, "Fast response", false));
    p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"bypass",1}, "Bypass", false));
    p.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"automation",1}, "Automation",
                                                    juce::StringArray{"Off","Write","Read"}, 0));
    return p;
}
VoxSurferProcessor::VoxSurferProcessor()
    : AudioProcessor(BusesProperties().withInput("Vocal", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)
          .withInput("Music", juce::AudioChannelSet::stereo(), false)),
      parameters(*this, nullptr, "VoxSurfer", layout()) {
    for(size_t i=0;i<parameterIds.size();++i)rawParameters[i]=parameters.getRawParameterValue(parameterIds[i]);
    startTimerHz(50);
}
VoxSurferProcessor::~VoxSurferProcessor() {
    stopTimer();
    if (writingGesture) parameters.getParameter("rider")->endChangeGesture();
}
void VoxSurferProcessor::prepareToPlay(double rate, int) { engine.prepare(rate); setLatencySamples(0); }
bool VoxSurferProcessor::isBusesLayoutSupported(const BusesLayout& b) const {
    const auto main = b.getMainInputChannelSet();
    if ((main != juce::AudioChannelSet::mono() && main != juce::AudioChannelSet::stereo())
        || main != b.getMainOutputChannelSet()) return false;
    if (b.inputBuses.size() > 1) {
        const auto side = b.getChannelSet(true,1);
        if (!side.isDisabled() && side != juce::AudioChannelSet::mono() && side != juce::AudioChannelSet::stereo()) return false;
    }
    return true;
}
void VoxSurferProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    auto main = getBusBuffer(buffer, true, 0);
    auto output = getBusBuffer(buffer, false, 0);
    auto side = getBusCount(true) > 1 ? getBusBuffer(buffer, true, 1) : juce::AudioBuffer<float>{};
    for (int ch=0; ch<output.getNumChannels(); ++ch)
        if (output.getWritePointer(ch) != main.getReadPointer(ch)) output.copyFrom(ch,0,main,ch,0,buffer.getNumSamples());
    voxsurfer::Settings s;
    s.target=value("target"); s.vocalSensitivity=value("vocal"); s.musicSensitivity=value("music");
    s.minimum=value("minimum"); s.maximum=value("maximum"); s.idle=value("idle"); s.output=value("output");
    s.spill=value("spill"); s.fast=value("fast")>.5f; s.bypass=value("bypass")>.5f;
    s.read=value("automation")>1.5f; s.manual=touching.load(); s.manualGain=value("rider");
    engine.process(output.getArrayOfWritePointers(),output.getNumChannels(),buffer.getNumSamples(),
                   side.getArrayOfReadPointers(),side.getNumChannels(),s);
    const auto& m=engine.meters(); inputDb=m.input; outputDb=m.output; musicDb=m.music; rideDb=m.ride; active=m.active;
    if(m.clip) clip=true;
    sidechainConnected=side.getNumChannels()>0;
    bool running = false;
    if (auto* ph=getPlayHead()) if(auto pos=ph->getPosition()) running=pos->getIsPlaying();
    playing=running; offline=isNonRealtime();
}
void VoxSurferProcessor::set(const char* id, float v) {
    auto* p=parameters.getParameter(id); p->beginChangeGesture();
    p->setValueNotifyingHost(p->convertTo0to1(v)); p->endChangeGesture();
}
void VoxSurferProcessor::timerCallback() {
    const auto write = value("automation")>.5f && value("automation")<1.5f && playing && !offline && !touching;
    auto* rider=parameters.getParameter("rider");
    if(write && !writingGesture) { rider->beginChangeGesture(); writingGesture=true; }
    if(!write && writingGesture) { rider->endChangeGesture(); writingGesture=false; }
    if(write) rider->setValueNotifyingHost(rider->convertTo0to1(rideDb.load()));
}
void VoxSurferProcessor::beginManualRide() {
    // Called on the message thread before the manual parameter gesture starts.
    touching=true;
    if(writingGesture) { parameters.getParameter("rider")->endChangeGesture();writingGesture=false; }
}
juce::AudioProcessorParameter* VoxSurferProcessor::getBypassParameter() const { return parameters.getParameter("bypass"); }
const juce::String VoxSurferProcessor::getProgramName(int n) {
    return juce::StringArray{"Default","Gentle vocal","Forward lead","Dialogue"}[juce::jlimit(0,3,n)];
}
void VoxSurferProcessor::setCurrentProgram(int n) {
    currentProgram=juce::jlimit(0,3,n);
    const float presets[4][7]={{-21,0,0,-6,6,0,0},{-23,-2,-6,-3,3,0,0},{-18,2,2,-6,8,0,1},{-20,4,-12.1f,-8,8,0,0}};
    const char* ids[]={"target","vocal","music","minimum","maximum","output","fast"};
    for(int i=0;i<7;++i) set(ids[i],presets[currentProgram.load()][i]);
    set("idle",0); set("rider",0); set("spill",-48); set("automation",0);
}
void VoxSurferProcessor::getStateInformation(juce::MemoryBlock& data) {
    auto state=parameters.copyState(); state.setProperty("program",currentProgram.load(),nullptr);
    state.setProperty("editorWidth",editorWidth.load(),nullptr);state.setProperty("editorHeight",editorHeight.load(),nullptr);
    if(auto xml=state.createXml()) copyXmlToBinary(*xml,data);
}
void VoxSurferProcessor::setStateInformation(const void* data,int bytes) {
    if(auto xml=getXmlFromBinary(data,bytes)) if(xml->hasTagName(parameters.state.getType())) {
        auto state=juce::ValueTree::fromXml(*xml);
        currentProgram=juce::jlimit(0,3,static_cast<int>(state.getProperty("program",0)));
        editorWidth=juce::jlimit(720,1920,static_cast<int>(state.getProperty("editorWidth",960)));
        editorHeight=static_cast<int>(std::round(editorWidth.load()*680.0/960.0));
        parameters.replaceState(state);
    }
}
juce::AudioProcessorEditor* VoxSurferProcessor::createEditor() { return new VoxSurferEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VoxSurferProcessor(); }
