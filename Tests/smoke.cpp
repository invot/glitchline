#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <cstdio>
#include <memory>
namespace {int failures=0;void check(bool ok,const char* s){std::printf("%s %s\n",ok?"[ok]":"[FAIL]",s);if(!ok)++failures;}}
namespace {
juce::Slider* findSlider(juce::Component& root,const juce::String& name){
    for(auto* child:root.getChildren()){
        if(auto* slider=dynamic_cast<juce::Slider*>(child);slider&&slider->getName()==name)return slider;
        if(auto* found=findSlider(*child,name))return found;
    }
    return nullptr;
}
}
int main(int argc,char** argv){
    juce::ScopedJuceInitialiser_GUI gui;
    GlitchlineProcessor p;
    p.setValue("mix",.731f);p.setValue("bits",6.2f);p.setValue("foldOn",1);
    juce::MemoryBlock state;p.getStateInformation(state);p.loadPreset(6);p.setStateInformation(state.getData(),int(state.getSize()));
    check(std::abs(p.value("mix")-.731f)<.0001f&&std::abs(p.value("bits")-6.2f)<.001f&&p.value("foldOn")>.5f,"host state restores continuous and toggle parameters");
    p.loadPreset(3);p.getStateInformation(state);p.loadPreset(1);p.setStateInformation(state.getData(),int(state.getSize()));
    check(int(p.parameters.state.getProperty("startingPreset"))==3,"starting preset survives host state recall");
    p.setValue("mix",.731f);
    p.setStateInformation("garbage",7);check(std::abs(p.value("mix")-.731f)<.0001f,"invalid state leaves settings intact");
    for(int channels:{1,2})for(int preset=0;preset<7;++preset){
        p.loadPreset(preset);p.setPlayConfigDetails(channels,channels,48000,256);p.prepareToPlay(48000,256);
        juce::AudioBuffer<float> b(channels,256);juce::MidiBuffer m;bool finite=true;float peak=0;
        for(int block=0;block<40;++block){for(int ch=0;ch<channels;++ch)for(int i=0;i<256;++i)b.setSample(ch,i,.25f*std::sin(float((block*256+i)*.061)));p.processBlock(b,m);for(int ch=0;ch<channels;++ch)for(int i=0;i<256;++i){float x=b.getSample(ch,i);finite=finite&&std::isfinite(x);peak=std::max(peak,std::abs(x));}}
        check(finite&&peak>.001f&&peak<1,"factory preset renders audible finite mono/stereo audio");p.releaseResources();
    }
    check(p.getLatencySamples()==0,"plugin reports zero latency");
    p.loadPreset(0);
    std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());check(editor&&editor->getWidth()==1040,"editor opens at intended size");
    if(auto* slider=findSlider(*editor,"mix")){
        check(slider->getTextFromValue(.65)=="65%"&&std::abs(slider->getValueFromText("25%")-.25)<.001,"mix field formats and parses human-readable percentages");
        slider->setValue(.42,juce::sendNotificationSync);check(std::abs(p.value("mix")-.42f)<.001,"editor slider updates the processor parameter");
    }else check(false,"mix control exists");
    if(auto* slider=findSlider(*editor,"rate"))check(slider->getTextFromValue(16000)=="16.0 kHz"&&std::abs(slider->getValueFromText("8 kHz")-8000)<1,"sample-rate field formats and parses kHz");else check(false,"sample-rate control exists");
    p.loadPreset(0);
    juce::String snapshot;
    for(int i=1;i<argc-1;++i)if(juce::String(argv[i])=="--snapshot")snapshot=juce::String::fromUTF8(argv[i+1]);
    if(snapshot.isNotEmpty()){
        juce::File file(snapshot);file.getParentDirectory().createDirectory();
        auto save=[&](juce::AudioProcessorEditor& e,juce::File target,const char* what){target.deleteFile();juce::FileOutputStream out(target);check(out.openedOk()&&juce::PNGImageFormat().writeImageToStream(e.createComponentSnapshot(e.getLocalBounds()),out),what);};
        save(*editor,file,"editor screenshot saved");
        editor->setSize(884,612);save(*editor,file.getSiblingFile("glitchline-small.png"),"smallest editor screenshot saved");
        p.loadPreset(5);
        std::unique_ptr<juce::AudioProcessorEditor> failure(p.createEditor());
        check(failure!=nullptr,"alternate preset editor opens");
        if(failure)save(*failure,file.getSiblingFile("glitchline-total-failure.png"),"alternate preset screenshot saved");
    }
    // Host bypass callback must preserve values, including peaks above 0 dBFS.
    juce::AudioBuffer<float> bypassed(2,32);for(int ch=0;ch<2;++ch)for(int i=0;i<32;++i)bypassed.setSample(ch,i,1.2f);juce::MidiBuffer midi;p.processBlockBypassed(bypassed,midi);check(bypassed.getSample(0,0)==1.2f,"host bypass passes audio unchanged");
    std::printf("%d smoke failures\n",failures);return failures?1:0;
}
