#include "PluginEditor.h"
#include <iostream>
#include <stdexcept>
static void verify(bool ok,const char* message) { if(!ok) throw std::runtime_error(message); }
static void integration() {
    VoxSurferProcessor p;
    verify(p.value("target")==-21 && p.value("minimum")==-6 && p.value("maximum")==6,"Reference defaults");
    auto layout=p.getBusesLayout();
    layout.inputBuses.set(0,juce::AudioChannelSet::mono());layout.outputBuses.set(0,juce::AudioChannelSet::mono());
    verify(p.isBusesLayoutSupported(layout),"Mono layout");
    layout.outputBuses.set(0,juce::AudioChannelSet::stereo());
    verify(!p.isBusesLayoutSupported(layout),"Reject mismatched channels");
    p.setCurrentProgram(2);p.set("target",-25.3f);p.set("automation",2);p.set("rider",4.25f);
    p.editorWidth=1200;p.editorHeight=850;
    juce::MemoryBlock saved;p.getStateInformation(saved);
    VoxSurferProcessor recalled;recalled.setStateInformation(saved.getData(),static_cast<int>(saved.getSize()));
    verify(std::abs(recalled.value("target")+25.3f)<.01f && recalled.getCurrentProgram()==2,"State roundtrip");
    verify(std::abs(recalled.value("rider")-4.25f)<.011f && recalled.value("automation")==2,"Automation state roundtrip");
    verify(recalled.editorWidth==1200 && recalled.editorHeight==850,"Editor size state roundtrip");
    recalled.setStateInformation("invalid",7);verify(recalled.value("automation")==2,"Reject malformed state");
    recalled.prepareToPlay(48000,512);
    juce::AudioBuffer<float> audio(2,512);juce::MidiBuffer midi;
    for(int block=0;block<150;++block) {
        for(int ch=0;ch<2;++ch)for(int i=0;i<512;++i)audio.setSample(ch,i,.05f);
        recalled.processBlock(audio,midi);
    }
    verify(std::abs(recalled.rideDb.load()-4.25f)<.02f,"Processor applies host Rider parameter");
    verify(!recalled.sidechainConnected,"Disabled sidechain has no phantom input");
    auto buses=recalled.getBusesLayout();buses.inputBuses.set(1,juce::AudioChannelSet::stereo());
    verify(recalled.setBusesLayout(buses),"Enable music sidechain");
    juce::AudioBuffer<float> withSidechain(4,512);withSidechain.clear();recalled.processBlock(withSidechain,midi);
    verify(recalled.sidechainConnected,"Music sidechain routing");
    std::cout<<"PASS JUCE defaults, buses, state, malformed state, host read, sidechain\n";
}
int main(int argc,char** argv) {
    juce::ScopedJuceInitialiser_GUI gui;
    try { integration(); }catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 3;}
    if(argc>1 && juce::String(argv[1])=="--test-only")return 0;
    VoxSurferProcessor p;p.prepareToPlay(48000,512);
    std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
    if(argc>2){const auto width=juce::jlimit(720,1920,juce::String(argv[2]).getIntValue());editor->setSize(width,width*680/960);}
    verify(editor->isResizable(),"Editor must be host resizable");
    editor->setVisible(true);
    auto image=editor->createComponentSnapshot(editor->getLocalBounds(),true,1.5f);
    juce::File file(argc>1?juce::String(argv[1]):juce::File::getCurrentWorkingDirectory().getChildFile("VoxSurfer.png").getFullPathName());
    auto stream=file.createOutputStream();
    if(!stream) return 1;
    stream->setPosition(0);stream->truncate();
    juce::PNGImageFormat format;
    if(!format.writeImageToStream(image,*stream))return 2;
    std::cout<<file.getFullPathName()<<std::endl;
    return 0;
}
