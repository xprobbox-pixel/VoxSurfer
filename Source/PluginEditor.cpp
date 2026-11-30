#include "PluginEditor.h"
#include <BinaryData.h>

namespace {
const juce::Colour bg{0xff1c2128}, surface{0xff252b33}, well{0xff151a20}, edge{0xff39424e};
const juce::Colour ink{0xffe8eaed}, muted{0xff929ba8}, mint{0xff55dcc5}, amber{0xffeeb55d};
void round(juce::Graphics& g,juce::Rectangle<float> r,juce::Colour c,float radius=8) { g.setColour(c);g.fillRoundedRectangle(r,radius); }
}
VoxSurferLook::VoxSurferLook() {
    regular=juce::Typeface::createSystemTypefaceFor(BinaryData::InterRegular_ttf,BinaryData::InterRegular_ttfSize);
    boldFace=juce::Typeface::createSystemTypefaceFor(BinaryData::InterBold_ttf,BinaryData::InterBold_ttfSize);
    setColour(juce::Slider::textBoxTextColourId,ink); setColour(juce::Slider::textBoxBackgroundColourId,well);
    setColour(juce::Slider::textBoxOutlineColourId,edge); setColour(juce::Slider::textBoxHighlightColourId,mint.withAlpha(.3f));
    setColour(juce::ComboBox::backgroundColourId,well); setColour(juce::ComboBox::outlineColourId,edge);
    setColour(juce::ComboBox::textColourId,ink); setColour(juce::PopupMenu::backgroundColourId,bg);
    setColour(juce::PopupMenu::textColourId,ink); setColour(juce::PopupMenu::highlightedBackgroundColourId,edge);
    setColour(juce::TextButton::textColourOffId,muted); setColour(juce::TextButton::textColourOnId,mint);
    setColour(juce::TooltipWindow::backgroundColourId,well); setColour(juce::TooltipWindow::textColourId,ink);
}
juce::Font VoxSurferLook::font(float size,bool bold) const { return juce::Font(juce::FontOptions(bold?boldFace:regular).withHeight(size)); }
void VoxSurferLook::drawButtonBackground(juce::Graphics& g,juce::Button& b,const juce::Colour&,bool hover,bool down) {
    auto r=b.getLocalBounds().toFloat().reduced(1);
    round(g,r.translated(0,2),juce::Colours::black.withAlpha(.35f));
    round(g,r,b.getToggleState()?mint.withAlpha(.12f):down?well:hover?edge:surface,6);
    g.setColour(b.getToggleState()?mint.withAlpha(.6f):edge);g.drawRoundedRectangle(r,6,1);
}
void VoxSurferLook::drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float start,float end,juce::Slider&) {
    auto r=juce::Rectangle<float>(static_cast<float>(x),static_cast<float>(y),static_cast<float>(w),static_cast<float>(h)).reduced(10);
    auto size=juce::jmin(r.getWidth(),r.getHeight());r=r.withSizeKeepingCentre(size,size);
    const auto cx=r.getCentreX(),cy=r.getCentreY(),radius=size*.5f;
    juce::Path arc;arc.addCentredArc(cx,cy,radius,radius,0,start,end,true);
    g.setColour(well);g.strokePath(arc,juce::PathStrokeType(4));
    juce::Path activeArc;activeArc.addCentredArc(cx,cy,radius,radius,0,start,start+pos*(end-start),true);
    g.setColour(mint);g.strokePath(activeArc,juce::PathStrokeType(3,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    auto cap=r.reduced(8);g.setColour(juce::Colours::black.withAlpha(.4f));g.fillEllipse(cap.translated(3,5));
    g.setGradientFill(juce::ColourGradient(edge,cap.getX(),cap.getY(),well,cap.getRight(),cap.getBottom(),false));g.fillEllipse(cap);
    g.setColour(juce::Colour(0xff4b5562));g.drawEllipse(cap,1);
    const auto angle=start+pos*(end-start);
    g.setColour(ink);g.drawLine(cx+std::sin(angle)*(radius-20),cy-std::cos(angle)*(radius-20),cx+std::sin(angle)*(radius-12),cy-std::cos(angle)*(radius-12),2.5f);
}
void VoxSurferLook::drawLinearSlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float,float,juce::Slider::SliderStyle style,juce::Slider& slider) {
    const bool horizontal=style==juce::Slider::LinearHorizontal;
    if(horizontal) {
        auto track=juce::Rectangle<float>(static_cast<float>(x),static_cast<float>(y+h/2-4),static_cast<float>(w),8);
        round(g,track,well,4);round(g,{static_cast<float>(x),track.getY()+2,juce::jmax(0.f,pos-x),4},mint.withAlpha(.6f),2);
        auto thumb=juce::Rectangle<float>(pos-10,track.getCentreY()-13,20,26);
        round(g,thumb.translated(1,3),juce::Colours::black.withAlpha(.4f),5);round(g,thumb,edge,5);
        g.setColour(mint);g.drawVerticalLine(static_cast<int>(pos),thumb.getY()+6,thumb.getBottom()-6);
    } else {
        const float cx=x+w*.5f;
        round(g,{cx-6,static_cast<float>(y),12,static_cast<float>(h)},well,6);
        g.setColour(edge);g.drawVerticalLine(static_cast<int>(cx-6),static_cast<float>(y+2),static_cast<float>(y+h-2));
        const auto zero=static_cast<float>(y)+static_cast<float>(h)*static_cast<float>(slider.getMaximum()/(slider.getMaximum()-slider.getMinimum()));
        round(g,{cx-2,juce::jmin(pos,zero),4,juce::jmax(2.f,std::abs(pos-zero))},mint.withAlpha(.7f),2);
        const float tw=slider.getName()=="rider"?68.f:48.f;
        auto thumb=juce::Rectangle<float>(cx-tw*.5f,pos-17,tw,34);
        round(g,thumb.translated(2,4),juce::Colours::black.withAlpha(.5f),6);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff687583),0,thumb.getY(),juce::Colour(0xff303943),0,thumb.getBottom(),false));
        g.fillRoundedRectangle(thumb,6);g.setColour(juce::Colour(0xff7a8795));g.drawRoundedRectangle(thumb,6,1);
        g.setColour(well);g.drawHorizontalLine(static_cast<int>(pos)-1,thumb.getX()+8,thumb.getRight()-8);
        g.setColour(mint);g.drawHorizontalLine(static_cast<int>(pos),thumb.getX()+8,thumb.getRight()-8);
    }
}
void VoxSurferEditor::setup(juce::Slider& s,const char* id,juce::Slider::SliderStyle style) {
    canvas.addAndMakeVisible(s);s.setName(id);s.setSliderStyle(style);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,76,25);s.setTextValueSuffix(" dB");
    s.setDoubleClickReturnValue(true,audioProcessor.parameters.getParameter(id)->convertFrom0to1(audioProcessor.parameters.getParameter(id)->getDefaultValue()));
    if(std::strcmp(id,"rider")!=0) attachments.push_back(std::make_unique<Attachment>(audioProcessor.parameters,id,s));
    else s.setRange(-12,12,.01);
}
VoxSurferEditor::VoxSurferEditor(VoxSurferProcessor& p):AudioProcessorEditor(p),audioProcessor(p) {
    setLookAndFeel(&look);
    addAndMakeVisible(canvas);
    logo=juce::ImageCache::getFromMemory(BinaryData::VoxSurferlogo_png,BinaryData::VoxSurferlogo_pngSize);
    setResizable(true,true);
    setResizeLimits(720,510,1920,1360);
    getConstrainer()->setFixedAspectRatio(960.0/680.0);
    setSize(p.editorWidth.load(),p.editorHeight.load());
    setup(target,"target",juce::Slider::LinearHorizontal);
    setup(vocal,"vocal",juce::Slider::RotaryHorizontalVerticalDrag);setup(music,"music",juce::Slider::RotaryHorizontalVerticalDrag);
    setup(minRide,"minimum",juce::Slider::LinearVertical);setup(maxRide,"maximum",juce::Slider::LinearVertical);
    setup(rider,"rider",juce::Slider::LinearVertical);setup(output,"output",juce::Slider::LinearVertical);
    setup(idle,"idle",juce::Slider::LinearHorizontal);setup(spill,"spill",juce::Slider::LinearHorizontal);
    idle.setTextBoxStyle(juce::Slider::TextBoxRight,false,76,25);
    target.setTooltip("Vocal target reference, -42 to 0 dBFS. Double-click any control to reset.");
    vocal.setTooltip("Higher sensitivity detects quieter vocal phrases; lower sensitivity ignores more background noise.");
    music.setTooltip("Amount of adaptation to instrumental sidechain dynamics. Route your music bus to the plugin's Music sidechain input.");
    minRide.setTooltip("Lower ride boundary. The engine maintains at least 1 dB between boundaries.");
    maxRide.setTooltip("Upper ride boundary. The engine maintains at least 1 dB between boundaries.");
    idle.setTooltip("Fader parking position between phrases, constrained by the ride limits.");
    spill.setTooltip("Vocal detection floor. Raise this for stage spill or noisy recordings.");
    rider.setTooltip("Automatic rider. Drag to override; release to resume. Read mode follows host automation.");
    output.setTooltip("Post-rider output trim. This plugin does not limit peaks; watch the clip indicator.");
    for(auto* b:{&slow,&fast,&off,&write,&read,&bypass,&resetClip}) { canvas.addAndMakeVisible(b);b->setClickingTogglesState(false); }
    slow.onClick=[this]{audioProcessor.set("fast",0);}; fast.onClick=[this]{audioProcessor.set("fast",1);};
    off.onClick=[this]{audioProcessor.set("automation",0);};write.onClick=[this]{audioProcessor.set("automation",1);};read.onClick=[this]{audioProcessor.set("automation",2);};
    bypass.onClick=[this]{audioProcessor.set("bypass",audioProcessor.value("bypass")>.5f?0.f:1.f);};
    resetClip.onClick=[this]{audioProcessor.clip=false;};
    write.setTooltip("Streams Rider fader moves to the host at 50 Hz during real-time playback. Arm the Rider parameter in your DAW. Offline Write is unavailable.");
    read.setTooltip("Follow your DAW's recorded Rider fader automation. Internal riding is suspended.");
    riderAttachment=std::make_unique<juce::ParameterAttachment>(*audioProcessor.parameters.getParameter("rider"),[this](float value){
        if(audioProcessor.value("automation")>1.5f)rider.setValue(value,juce::dontSendNotification);
    });
    riderAttachment->sendInitialUpdate();
    rider.onDragStart=[this]{audioProcessor.beginManualRide();riderAttachment->beginGesture();};
    rider.onValueChange=[this]{
        if(audioProcessor.touching)riderAttachment->setValueAsPartOfGesture(static_cast<float>(rider.getValue()));
        else {
            audioProcessor.beginManualRide();
            riderAttachment->setValueAsCompleteGesture(static_cast<float>(rider.getValue()));
            audioProcessor.touching=false;
        }
    };
    rider.onDragEnd=[this]{riderAttachment->endGesture();audioProcessor.touching=false;};
    minRide.onValueChange=[this]{ if(minRide.isMouseButtonDown() && minRide.getValue()>maxRide.getValue()-1)maxRide.setValue(minRide.getValue()+1); };
    maxRide.onValueChange=[this]{ if(maxRide.isMouseButtonDown() && maxRide.getValue()<minRide.getValue()+1)minRide.setValue(maxRide.getValue()-1); };
    canvas.addAndMakeVisible(presets);for(int n=0;n<4;++n)presets.addItem(audioProcessor.getProgramName(n),n+1);
    presets.setSelectedId(p.getCurrentProgram()+1,juce::dontSendNotification);
    presets.onChange=[this]{audioProcessor.setCurrentProgram(presets.getSelectedId()-1);};
    startTimerHz(30);timerCallback();
}
VoxSurferEditor::~VoxSurferEditor(){
    stopTimer();
    if(audioProcessor.touching)riderAttachment->endGesture();
    audioProcessor.touching=false;setLookAndFeel(nullptr);
}
void VoxSurferEditor::resized() {
    canvas.setBounds(0,0,960,680);
    canvas.setTransform(juce::AffineTransform::scale(juce::jmin(static_cast<float>(getWidth())/960.0f,static_cast<float>(getHeight())/680.0f)));
    audioProcessor.editorWidth=getWidth();audioProcessor.editorHeight=getHeight();
    presets.setBounds(618,36,198,34);bypass.setBounds(832,36,96,34);
    target.setBounds(210,123,570,54);
    vocal.setBounds(47,251,100,123);music.setBounds(155,251,100,123);
    slow.setBounds(56,406,84,30);fast.setBounds(156,406,84,30);
    spill.setBounds(50,465,202,44);
    minRide.setBounds(315,270,76,247);maxRide.setBounds(399,270,76,247);rider.setBounds(500,270,132,247);
    idle.setBounds(420,526,236,38);
    output.setBounds(756,270,104,247);resetClip.setBounds(783,534,64,24);
    off.setBounds(203,606,70,30);write.setBounds(281,606,70,30);read.setBounds(359,606,70,30);
}
void VoxSurferEditor::text(juce::Graphics& g,juce::String s,float x,float y,float w,float h,float size,juce::Colour c,bool bold,juce::Justification j) {
    g.setFont(look.font(size,bold));g.setColour(c);g.drawText(s,juce::Rectangle<float>(x,y,w,h),j,false);
}
void VoxSurferEditor::panel(juce::Graphics& g,juce::Rectangle<float> r) {
    round(g,r.translated(4,5),juce::Colours::black.withAlpha(.28f),16);
    g.setGradientFill(juce::ColourGradient(surface.brighter(.05f),r.getX(),r.getY(),surface.darker(.07f),r.getRight(),r.getBottom(),false));
    g.fillRoundedRectangle(r,16);g.setColour(edge.withAlpha(.6f));g.drawRoundedRectangle(r,16,1);
}
void VoxSurferEditor::paint(juce::Graphics& g) {
    g.fillAll(bg);
    g.addTransform(juce::AffineTransform::scale(juce::jmin(static_cast<float>(getWidth())/960.0f,static_cast<float>(getHeight())/680.0f)));
    if(logo.isValid())g.drawImageWithin(logo,30,6,184,92,juce::RectanglePlacement::centred|juce::RectanglePlacement::onlyReduceInSize);
    text(g,"VOCAL LEVEL RIDER",238,30,350,24,17,ink,true);
    text(g,"AUTOMATIC GAIN CONTROL",239,60,340,16,10,muted,true);
    panel(g,{32,104,896,88});panel(g,{32,208,240,368});panel(g,{288,208,400,368});panel(g,{704,208,224,368});panel(g,{32,592,896,56});
    text(g,"TARGET",52,120,150,22,11,muted,true);
    text(g,juce::String(audioProcessor.value("target"),1)+" dBFS",52,146,150,25,20,mint,true);
    text(g,"-42",212,163,40,16,9,muted);text(g,"0 dBFS",736,163,60,16,9,muted);
    auto levelX=juce::jmap(juce::jlimit(-42.f,0.f,input),-42.f,0.f,222.f,768.f);
    g.setColour(amber);g.fillEllipse(levelX-2,115,4,4);
    text(g,"ZERO LATENCY",802,124,106,18,10,mint,true,juce::Justification::centred);
    text(g,"GAIN, IN MOTION",792,150,124,16,9,muted,false,juce::Justification::centred);
    text(g,"DETECTION",52,224,180,20,11,muted,true);
    text(g,"VOCAL",54,376,90,18,10,ink,true,juce::Justification::centred);
    text(g,"MUSIC",160,376,90,18,10,ink,true,juce::Justification::centred);
    text(g,"SPILL",52,449,100,16,10,muted,true);
    const auto activity=audioProcessor.active.load();
    g.setColour(activity?mint:muted.darker(.5f));g.fillEllipse(54,538,6,6);
    text(g,activity?"VOCAL DETECTED":"WAITING FOR VOCAL",68,529,190,24,9,activity?mint:muted,true);
    const auto range=juce::jlimit(1.f,24.f,audioProcessor.value("maximum")-audioProcessor.value("minimum"));
    text(g,"RANGE / "+juce::String(range,1)+" dB",310,224,184,20,11,muted,true);
    text(g,"RIDER",530,224,105,20,11,muted,true,juce::Justification::centred);
    text(g,"MIN",321,249,65,17,9,muted,false,juce::Justification::centred);
    text(g,"MAX",405,249,65,17,9,muted,false,juce::Justification::centred);
    text(g,juce::String(displayRide>=0?"+":"")+juce::String(displayRide,1)+" dB",506,251,120,19,13,mint,true,juce::Justification::centred);
    for(int n=12;n>=-12;n-=6) {
        const auto y=juce::jmap(static_cast<float>(n),-12.f,12.f,474.f,287.f);
        text(g,(n>0?"+":"")+juce::String(n),638,y-7,30,14,9,muted);
        g.setColour(edge);g.drawHorizontalLine(static_cast<int>(y),628,633);
    }
    text(g,"IDLE",310,534,105,18,10,muted,true);
    text(g,"OUTPUT",728,224,170,20,11,muted,true);
    auto meter=[&](float x,float value) {
        round(g,{x,285,7,189},well,3);
        const auto height=juce::jmap(juce::jlimit(-48.f,0.f,value),-48.f,0.f,0.f,189.f);
        round(g,{x+1,474-height,5,height},value>-.1f?amber:mint,2);
    };
    meter(736,input);meter(883,out);
    text(g,"IN",726,488,28,16,9,muted,false,juce::Justification::centred);
    text(g,"OUT",873,488,32,16,9,muted,false,juce::Justification::centred);
    text(g,"AUTOMATION",52,608,140,24,10,muted,true);
    text(g,audioProcessor.sidechainConnected?"MUSIC SIDECHAIN CONNECTED":"MUSIC SIDECHAIN OPTIONAL",460,610,270,20,9,audioProcessor.sidechainConnected?mint:muted,true);
    text(g,"44.1 - 192 kHz",752,610,152,20,10,muted,false,juce::Justification::centredRight);
    text(g,"VOXSURFER  /  0.1.0",34,655,350,15,8,muted);
    text(g,"DOUBLE-CLICK TO RESET / DRAG CORNER TO RESIZE",585,655,327,15,8,muted,false,juce::Justification::centredRight);
    if(audioProcessor.value("bypass")>.5f) text(g,"BYPASSED",790,173,115,14,9,amber,true,juce::Justification::centred);
}
void VoxSurferEditor::timerCallback() {
    displayRide=audioProcessor.rideDb.load();input=juce::jmax(audioProcessor.inputDb.load(),input-2.f);out=juce::jmax(audioProcessor.outputDb.load(),out-2.f);
    if(!audioProcessor.touching && audioProcessor.value("automation")<1.5f) rider.setValue(displayRide,juce::dontSendNotification);
    slow.setToggleState(audioProcessor.value("fast")<.5f,juce::dontSendNotification);fast.setToggleState(audioProcessor.value("fast")>.5f,juce::dontSendNotification);
    off.setToggleState(audioProcessor.value("automation")<.5f,juce::dontSendNotification);
    write.setToggleState(audioProcessor.value("automation")>.5f && audioProcessor.value("automation")<1.5f,juce::dontSendNotification);
    read.setToggleState(audioProcessor.value("automation")>1.5f,juce::dontSendNotification);
    bypass.setToggleState(audioProcessor.value("bypass")>.5f,juce::dontSendNotification);
    resetClip.setToggleState(audioProcessor.clip.load(),juce::dontSendNotification);
    resetClip.setColour(juce::TextButton::textColourOnId,amber);
    presets.setSelectedId(audioProcessor.getCurrentProgram()+1,juce::dontSendNotification);
    repaint();
}
