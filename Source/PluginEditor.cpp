#include "PluginEditor.h"
#include "ui/Logo.h"
#include <cmath>
namespace {
constexpr const char* trackIds[] {"drive","bits","rate","fold","bias","damage","speed","tone","mix","output","mode","driveOn","crushOn","foldOn","corruptOn"};
const std::array<juce::Colour,4> colours{gl::ui::amber,gl::ui::teal,gl::ui::purple,gl::ui::brand};
juce::String format(const char* id,double v) {
    const juce::String s(id);
    if(s=="drive"||s=="output") return juce::String(v,1)+" dB";
    if(s=="bits") return juce::String(v,1)+" bit";
    if(s=="rate"||s=="tone") return juce::String(v/1000,1)+" kHz";
    if(s=="speed") return juce::String(v,1)+" Hz";
    return juce::String(int(std::round(v*100)))+"%";
}
}
void GlitchlineEditor::setup(juce::Slider& s,const char* id,juce::Colour c,bool rotary) {
    canvas.addAndMakeVisible(s);s.setName(id);s.setTitle(id);
    s.setSliderStyle(rotary?juce::Slider::RotaryHorizontalVerticalDrag:juce::Slider::LinearHorizontal);
    s.setTextBoxStyle(rotary?juce::Slider::TextBoxBelow:juce::Slider::TextBoxRight,false,rotary?100:76,22);
    s.setColour(juce::Slider::rotarySliderFillColourId,c);s.setColour(juce::Slider::trackColourId,c);
    s.setScrollWheelEnabled(false);
    sliderAttachments.push_back(std::make_unique<SliderAttachment>(processor.parameters,id,s));
    s.textFromValueFunction=[id](double v){return format(id,v);};
    s.valueFromTextFunction=[id](const juce::String& text){double v=text.getDoubleValue();juce::String parameter(id);if((parameter=="rate"||parameter=="tone")&&text.containsIgnoreCase("k"))v*=1000;if(parameter=="fold"||parameter=="bias"||parameter=="damage"||parameter=="mix")v/=100;return v;};
    s.updateText();
    s.setDoubleClickReturnValue(true,processor.parameters.getParameter(id)->convertFrom0to1(processor.parameters.getParameter(id)->getDefaultValue()));
}
GlitchlineEditor::GlitchlineEditor(GlitchlineProcessor& p):AudioProcessorEditor(p),processor(p) {
    setLookAndFeel(&look); addAndMakeVisible(canvas);
    setResizable(true,true);setResizeLimits(884,612,1560,1080);
    if(auto* c=getConstrainer())c->setFixedAspectRatio(1040.0/720.0);
    setSize(1040,720);
    for(auto* c:std::initializer_list<juce::Component*>{&preset,&mode,&bypass,&previous,&next})canvas.addAndMakeVisible(c);
    presetIndex=juce::jlimit(0,6,int(processor.parameters.state.getProperty("startingPreset",0)));
    preset.addItemList(GlitchlineProcessor::presetNames(),1);preset.setSelectedId(presetIndex+1,juce::dontSendNotification);
    preset.setTooltip("Choose a starting sound. Your adjustments are saved in the DAW project.");
    auto choose=[this](int index){for(int i=0;i<7;++i)preset.changeItemText(i+1,GlitchlineProcessor::presetNames()[i]);presetIndex=(index+7)%7;processor.loadPreset(presetIndex);preset.setSelectedId(presetIndex+1,juce::dontSendNotification);for(int i=0;i<15;++i)presetValues[size_t(i)]=processor.value(trackIds[i]);modified=false;};
    preset.onChange=[this,choose]{choose(preset.getSelectedItemIndex());};previous.onClick=[this,choose]{choose(presetIndex-1);};next.onClick=[this,choose]{choose(presetIndex+1);};
    bypass.setClickingTogglesState(true);bypass.setTooltip("Pass the original audio through. All effect settings are retained.");
    buttonAttachments.push_back(std::make_unique<ButtonAttachment>(processor.parameters,"bypass",bypass));
    const char* toggleIds[]{"driveOn","crushOn","foldOn","corruptOn"};
    const char* knobIds[]{"drive","bits","fold","damage"};
    const char* hints[]{"Drive the signal into soft saturation, hard clipping, or asymmetric fuzz.","Reduce amplitude resolution. Lower values add crunchy quantization.","Fold peaks back into the signal to create bright, metallic harmonics.","Introduce stereo-linked digital bit errors. No repeats or audio slicing."};
    for(int i=0;i<4;++i){
        auto& t=toggles[size_t(i)];canvas.addAndMakeVisible(t);t.setClickingTogglesState(true);t.setButtonText("ON");t.setTitle(juce::String(toggleIds[i]));t.setTooltip(juce::String("Enable or disable ")+knobIds[i]);
        buttonAttachments.push_back(std::make_unique<ButtonAttachment>(processor.parameters,toggleIds[i],t));
        setup(knobs[size_t(i)],knobIds[i],colours[size_t(i)],true);knobs[size_t(i)].setTooltip(hints[i]);
    }
    mode.addItemList({"Soft saturation","Hard clipping","Asymmetric fuzz"},1);
    modeAttachment=std::make_unique<ComboAttachment>(processor.parameters,"mode",mode);
    mode.setTooltip("Choose the drive circuit character.");
    setup(secondary[0],"rate",colours[1]);secondary[0].setTooltip("Sample-and-hold rate. Lower values create intentional aliasing and digital grit.");
    setup(secondary[1],"bias",colours[2]);secondary[1].setTooltip("Offset the wavefold circuit for asymmetric harmonics.");
    setup(secondary[2],"speed",colours[3]);secondary[2].setTooltip("How often the digital error pattern changes. This does not change playback speed.");
    setup(master[0],"tone",gl::ui::brand);master[0].setTooltip("Soften the processed signal with a low-pass filter. 20 kHz opens the filter completely.");
    setup(master[1],"mix",gl::ui::brand);master[1].setTooltip("Blend the original signal with the full effect chain.");
    setup(master[2],"output",gl::ui::brand);master[2].setTooltip("Final output trim. Active processing has a -0.2 dBFS sample-peak ceiling.");
    presetValues=GlitchlineProcessor::factoryValues(presetIndex);
    timerCallback();startTimerHz(30);
}
GlitchlineEditor::~GlitchlineEditor(){stopTimer();setLookAndFeel(nullptr);}
void GlitchlineEditor::resized(){
    canvas.setBounds(0,0,1040,720);canvas.setTransform(juce::AffineTransform::scale(float(getWidth())/1040.0f));
    previous.setBounds(561,24,32,32);preset.setBounds(601,24,274,32);next.setBounds(883,24,32,32);bypass.setBounds(927,24,92,32);
    for(int i=0;i<4;++i){const int x=20+i*255;toggles[size_t(i)].setBounds(x+168,298,47,24);knobs[size_t(i)].setBounds(x+38,350,160,142);}
    mode.setBounds(36,527,202,30);
    for(int i=0;i<3;++i)secondary[size_t(i)].setBounds(291+i*255,527,202,30);
    for(int i=0;i<3;++i)master[size_t(i)].setBounds(36+i*244,625,215,28);
}
void GlitchlineEditor::label(juce::Graphics& g,juce::String text,juce::Rectangle<int> r,float size,juce::Colour c,bool bold){gl::ui::font(g,size,bold);g.setColour(c);g.drawText(text,r,juce::Justification::centredLeft);}
void GlitchlineEditor::paint(juce::Graphics& g){
    using namespace gl::ui;
    g.fillAll(bg);g.addTransform(juce::AffineTransform::scale(float(getWidth())/1040.0f));
    ioline::branding::drawLogoMark(g,{20,20,40,40});label(g,"glitchline",{74,18,200,30},25,ink,true);label(g,"distort the ordinary",{75,49,240,16},11,muted);
    g.setColour(line);g.drawHorizontalLine(80,20,1020);
    label(g,"TEXTURE / DISTORTION",{20,94,260,20},11,brand,true);
    label(g,"Four circuits. A little damage. A different sound.",{377,94,643,20},13,muted);
    const juce::Rectangle<float> scopeBounds(20,130,1000,130);
    g.setColour(juce::Colour(0xff15171a));g.fillRoundedRectangle(scopeBounds,12);g.setColour(line);g.drawRoundedRectangle(scopeBounds,12,1);
    label(g,"OUTPUT TRACE",{38,141,200,18},10,muted,true);
    label(g,processor.value("bypass")>.5f?"BYPASSED":"LIVE  /  ZERO LATENCY",{805,141,198,18},10,brand,true);
    g.saveState();g.reduceClipRegion(38,171,964,70);
    g.setColour(line.withAlpha(.5f));g.drawHorizontalLine(206,38,1002);
    for(int i=0;i<17;++i)g.drawVerticalLine(38+i*60,174,242);
    juce::Path trace;float peak=0;
    const size_t start=size_t(processor.scopeWrite.load(std::memory_order_acquire));
    for(size_t i=0;i<processor.scope.size();++i){float v=processor.scope[(start+i)%processor.scope.size()].load(std::memory_order_relaxed);peak=std::max(peak,std::abs(v));float x=38+float(i)*964.0f/159;float y=206-std::clamp(v,-1.0f,1.0f)*33;if(i==0)trace.startNewSubPath(x,y);else trace.lineTo(x,y);}
    g.setColour(brand.withAlpha(.12f));g.strokePath(trace,juce::PathStrokeType(7));g.setColour(brand);g.strokePath(trace,juce::PathStrokeType(1.6f));
    g.restoreState();if(peak<.0001f)label(g,"Send audio to hear the damage",{370,183,320,25},13,muted);
    const char* titles[]{"DRIVE","CRUSH","FOLD","CORRUPT"};
    const char* descriptions[]{"Warmth to hard edges","Less resolution. More character.","Push harmonics past the edge","Controlled digital decay"};
    const char* knobLabels[]{"INPUT DRIVE","BIT DEPTH","FOLD AMOUNT","DAMAGE"};
    const char* subLabels[]{"CHARACTER","SAMPLE RATE","ASYMMETRY","ERROR RATE"};
    for(int i=0;i<4;++i){
        int x=20+i*255;juce::Rectangle<float> r(float(x),280,235,294);
        g.setColour(panel);g.fillRoundedRectangle(r,12);g.setColour(line);g.drawRoundedRectangle(r,12,1);
        g.setColour(colours[size_t(i)]);g.fillEllipse(float(x+16),305,5,5);
        label(g,titles[i],{x+29,295,134,24},14,ink,true);label(g,descriptions[i],{x+16,329,212,18},11,muted);
        label(g,knobLabels[i],{x+57,490,160,20},10,colours[size_t(i)],true);label(g,subLabels[i],{x+16,508,200,18},9,muted,true);
    }
    g.setColour(panel);g.fillRoundedRectangle(20,590,1000,88,12);g.setColour(line);g.drawRoundedRectangle(20,590,1000,88,12,1);
    label(g,"TONE",{36,603,210,18},10,muted,true);label(g,"DRY / WET",{280,603,210,18},10,muted,true);label(g,"OUTPUT",{524,603,210,18},10,muted,true);
    auto meter=[&](float v,int y,juce::String name){label(g,name,{787,y-6,35,18},9,muted,true);g.setColour(line);g.fillRoundedRectangle(823,float(y),175,5,2.5f);const float db=juce::Decibels::gainToDecibels(v,-60.0f);g.setColour(v>=.9773f?amber:brand);g.fillRoundedRectangle(823,float(y),175*juce::jlimit(0.0f,1.0f,(db+60)/60),5,2.5f);};
    meter(processor.inputPeak.load(),614,"IN");meter(processor.outputPeak.load(),644,"OUT");
    label(g,"Drag to shape  /  double-click to reset  /  click a value to type",{20,690,710,18},10,muted);
    label(g,"glitchline  /  1.0.0",{916,690,108,18},10,muted);
}
void GlitchlineEditor::timerCallback(){
    for(size_t i=0;i<toggles.size();++i){bool on=toggles[i].getToggleState();toggles[i].setButtonText(on?"ON":"OFF");knobs[i].setAlpha(on?1.0f:.4f);if(i==0)mode.setAlpha(on?1.0f:.4f);else secondary[i-1].setAlpha(on?1.0f:.4f);}
    bool changed=false;for(int i=0;i<15;++i)if(std::abs(processor.value(trackIds[i])-presetValues[size_t(i)])>.0001f)changed=true;
    if(changed!=modified){modified=changed;preset.changeItemText(presetIndex+1,GlitchlineProcessor::presetNames()[presetIndex]+(modified?" *":""));}
    repaint();
}
