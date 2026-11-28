#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
namespace gl::ui {
inline const juce::Colour bg{0xff101113}, panel{0xff1c1e22}, line{0xff33363d}, ink{0xffeeeff2}, muted{0xff9399a4};
inline const juce::Colour teal{0xff56dfce}, amber{0xffedba75}, purple{0xffb29aff}, coral{0xffff8585};
inline void font(juce::Graphics& g, float size, bool bold=false) { g.setFont(juce::Font(juce::FontOptions(size, bold ? juce::Font::bold : juce::Font::plain))); }
inline void logo(juce::Graphics& g, juce::Rectangle<float> b) {
    g.setColour(teal.withAlpha(0.08f)); g.fillRoundedRectangle(b, b.getWidth()*0.24f);
    g.setColour(teal.withAlpha(0.6f)); g.drawRoundedRectangle(b.reduced(0.6f),b.getWidth()*0.24f,1);
    juce::Path p;
    const float coords[][2] {{.19f,.59f},{.32f,.59f},{.32f,.29f},{.46f,.29f},{.46f,.73f},{.61f,.73f},{.61f,.43f},{.8f,.43f}};
    for (int i=0;i<8;++i) { auto x=b.getX()+coords[i][0]*b.getWidth(), y=b.getY()+coords[i][1]*b.getHeight(); if(i==0)p.startNewSubPath(x,y);else p.lineTo(x,y); }
    g.setColour(teal); g.strokePath(p,juce::PathStrokeType(b.getWidth()*0.055f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
}
class Look final : public juce::LookAndFeel_V4 {
public:
    Look() {
        setColour(juce::Slider::textBoxTextColourId,ink); setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);
        setColour(juce::Slider::textBoxBackgroundColourId,juce::Colours::transparentBlack);
        setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff272a30)); setColour(juce::ComboBox::textColourId,ink);
        setColour(juce::ComboBox::outlineColourId,line); setColour(juce::PopupMenu::backgroundColourId,panel);
        setColour(juce::PopupMenu::textColourId,ink); setColour(juce::PopupMenu::highlightedBackgroundColourId,teal.withAlpha(0.2f));
        setColour(juce::TextButton::buttonColourId,juce::Colour(0xff272a30)); setColour(juce::TextButton::textColourOffId,ink);
        setColour(juce::TextButton::textColourOnId,bg); setColour(juce::TextButton::buttonOnColourId,teal);
    }
    void drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float start,float end,juce::Slider& s) override {
        auto b=juce::Rectangle<float>(float(x),float(y),float(w),float(h)).withSizeKeepingCentre(108,108).reduced(6);
        auto centre=b.getCentre(); auto radius=b.getWidth()*0.5f;
        g.setColour(juce::Colour(0xff24272d)); g.fillEllipse(b.reduced(9));
        juce::Path track, arc;
        track.addCentredArc(centre.x,centre.y,radius,radius,0,start,end,true);
        g.setColour(line);g.strokePath(track,juce::PathStrokeType(4,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
        arc.addCentredArc(centre.x,centre.y,radius,radius,0,start,start+pos*(end-start),true);
        auto colour=s.findColour(juce::Slider::rotarySliderFillColourId);
        g.setColour(colour);g.strokePath(arc,juce::PathStrokeType(4,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
        const float angle=start+pos*(end-start);
        g.drawLine(centre.x+std::sin(angle)*27,centre.y-std::cos(angle)*27,centre.x+std::sin(angle)*36,centre.y-std::cos(angle)*36,2);
    }
    void drawLinearSlider(juce::Graphics& g,int x,int y,int w,int h,float position,float,float,juce::Slider::SliderStyle,juce::Slider& s) override {
        const float cy=float(y+h/2);
        g.setColour(line);g.fillRoundedRectangle(float(x),cy-2,float(w),4,2);
        g.setColour(s.findColour(juce::Slider::trackColourId)); g.fillRoundedRectangle(float(x),cy-2,std::max(0.0f,position-x),4,2);
        g.fillEllipse(position-4,cy-4,8,8);
    }
    void drawButtonBackground(juce::Graphics& g,juce::Button& b,const juce::Colour&,bool hover,bool down) override {
        auto r=b.getLocalBounds().toFloat().reduced(.5f);
        g.setColour(b.getToggleState()?teal:(hover||down?juce::Colour(0xff353940):juce::Colour(0xff272a30)));
        g.fillRoundedRectangle(r,6);g.setColour(line);g.drawRoundedRectangle(r,6,1);
    }
};
}
