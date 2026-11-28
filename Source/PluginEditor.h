#pragma once
#include "PluginProcessor.h"
#include "ui/Theme.h"

class GlitchlineEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit GlitchlineEditor(GlitchlineProcessor&);
    ~GlitchlineEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    void timerCallback() override;
    void label(juce::Graphics&,juce::String,juce::Rectangle<int>,float,juce::Colour,bool=false);
    void setup(juce::Slider&,const char*,juce::Colour,bool rotary=false);
    GlitchlineProcessor& processor;
    gl::ui::Look look;
    juce::Component canvas;
    juce::ComboBox preset, mode;
    juce::TextButton bypass{"BYPASS"}, previous{"<"}, next{">"};
    std::array<juce::TextButton,4> toggles;
    std::array<juce::Slider,4> knobs;
    std::array<juce::Slider,3> secondary, master;
    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<ButtonAttachment>> buttonAttachments;
    std::unique_ptr<ComboAttachment> modeAttachment;
    juce::TooltipWindow tooltip{this,700};
    int presetIndex=0;
    bool modified=false;
    std::array<float,15> presetValues{};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GlitchlineEditor)
};
