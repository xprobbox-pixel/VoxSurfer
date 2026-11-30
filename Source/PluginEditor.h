#pragma once
#include "PluginProcessor.h"

class VoxSurferLook final : public juce::LookAndFeel_V4 {
public:
    VoxSurferLook();
    juce::Font font(float size, bool bold=false) const;
    juce::Font getTextButtonFont(juce::TextButton&, int) override { return font(11,true); }
    juce::Font getComboBoxFont(juce::ComboBox&) override { return font(12); }
    juce::Font getLabelFont(juce::Label&) override { return font(12); }
    void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override;
    void drawLinearSlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider::SliderStyle,juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&,juce::Button&,const juce::Colour&,bool,bool) override;
private:
    juce::Typeface::Ptr regular, boldFace;
};
class VoxSurferEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit VoxSurferEditor(VoxSurferProcessor&);
    ~VoxSurferEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    void setup(juce::Slider&, const char*, juce::Slider::SliderStyle);
    void text(juce::Graphics&,juce::String,float,float,float,float,float,juce::Colour,bool=false,juce::Justification=juce::Justification::centredLeft);
    void panel(juce::Graphics&,juce::Rectangle<float>);
    VoxSurferProcessor& audioProcessor;
    VoxSurferLook look;
    juce::Component canvas;
    juce::Image logo;
    juce::Slider target, vocal, music, minRide, maxRide, rider, output, idle, spill;
    juce::TextButton slow{"SLOW"}, fast{"FAST"}, off{"OFF"}, write{"WRITE"}, read{"READ"}, bypass{"BYPASS"}, resetClip{"CLIP"};
    juce::ComboBox presets;
    juce::TooltipWindow tooltips{this,700};
    using Attachment=juce::AudioProcessorValueTreeState::SliderAttachment;
    std::vector<std::unique_ptr<Attachment>> attachments;
    std::unique_ptr<juce::ParameterAttachment> riderAttachment;
    float displayRide=0, input=-100, out=-100;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VoxSurferEditor)
};
