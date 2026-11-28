#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace {
constexpr const char* ids[] {"drive", "bits", "rate", "fold", "bias", "damage", "speed", "tone", "mix", "output", "mode", "driveOn", "crushOn", "foldOn", "corruptOn", "bypass"};
}
juce::AudioProcessorValueTreeState::ParameterLayout GlitchlineProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto add = [&](const char* id, const char* name, float lo, float hi, float interval, float start, float skew = 1.0f) {
        l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id, 1}, name,
            juce::NormalisableRange<float>(lo, hi, interval, skew), start));
    };
    add("drive", "Drive", 0, 36, 0.1f, 12);
    add("bits", "Bit depth", 2, 16, 0.1f, 10);
    add("rate", "Sample rate", 400, 48000, 1, 16000, 0.35f);
    add("fold", "Fold", 0, 1, 0.001f, 0.25f);
    add("bias", "Fold bias", -0.5f, 0.5f, 0.001f, 0);
    add("damage", "Corruption", 0, 1, 0.001f, 0.15f);
    add("speed", "Corruption rate", 1, 80, 0.1f, 12, 0.5f);
    add("tone", "Tone cutoff", 800, 20000, 1, 18000, 0.4f);
    add("mix", "Dry / wet", 0, 1, 0.001f, 0.65f);
    add("output", "Output", -24, 6, 0.1f, -3);
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"mode", 1}, "Drive character", juce::StringArray{"Soft", "Hard", "Fuzz"}, 0));
    for (auto id : {"driveOn", "crushOn", "foldOn", "corruptOn", "bypass"})
        l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{id, 1}, juce::String(id), juce::String(id) == "driveOn" || juce::String(id) == "crushOn"));
    return l;
}
GlitchlineProcessor::GlitchlineProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "GlitchlineState", layout()) {
    for (size_t i = 0; i < raw.size(); ++i) raw[i] = parameters.getRawParameterValue(ids[i]);
}
void GlitchlineProcessor::prepareToPlay(double sr, int) {
    engine.prepare(sr); engine.setSettings(settings()); setLatencySamples(0);
    inputPeak = 0; outputPeak = 0; scopeCounter = scopeIndex = 0; scopeWrite = 0;
    for (auto& x : scope) x.store(0);
}
bool GlitchlineProcessor::isBusesLayoutSupported(const BusesLayout& b) const {
    auto out = b.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo()) && out == b.getMainInputChannelSet();
}
gl::Settings GlitchlineProcessor::settings() const {
    gl::Settings s;
    s.drive=raw[0]->load(); s.bits=raw[1]->load(); s.rate=raw[2]->load(); s.fold=raw[3]->load();
    s.bias=raw[4]->load(); s.damage=raw[5]->load(); s.speed=raw[6]->load(); s.tone=raw[7]->load();
    s.mix=raw[8]->load(); s.output=raw[9]->load(); s.mode=int(raw[10]->load());
    s.driveOn=raw[11]->load()>0.5f; s.crushOn=raw[12]->load()>0.5f; s.foldOn=raw[13]->load()>0.5f;
    s.corruptOn=raw[14]->load()>0.5f; s.bypass=raw[15]->load()>0.5f;
    return s;
}
void GlitchlineProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals denormals;
    midi.clear();
    const int n = buffer.getNumSamples();
    if (n == 0) return;
    for (int ch = getTotalNumInputChannels(); ch < buffer.getNumChannels(); ++ch) buffer.clear(ch, 0, n);
    const int channels = std::min(2, getTotalNumInputChannels());
    float in = 0;
    for (int ch=0; ch<channels; ++ch) in = std::max(in, buffer.getMagnitude(ch, 0, n));
    engine.setSettings(settings());
    engine.process(buffer.getArrayOfWritePointers(), channels, n);
    float out = 0;
    for (int ch=0; ch<channels; ++ch) out = std::max(out, buffer.getMagnitude(ch, 0, n));
    const float decay = float(std::exp(-double(n) / (getSampleRate() * 0.25)));
    inputPeak.store(std::max(in, inputPeak.load() * decay));
    outputPeak.store(std::max(out, outputPeak.load() * decay));
    if (channels > 0) for (int i=0; i<n; ++i) {
        if (++scopeCounter >= std::max(1, int(getSampleRate() / 1800))) {
            scopeCounter=0; scope[size_t(scopeIndex)].store(buffer.getSample(0, i), std::memory_order_relaxed);
            scopeIndex=(scopeIndex+1)%int(scope.size());
        }
    }
    scopeWrite.store(scopeIndex, std::memory_order_release);
}
void GlitchlineProcessor::processBlockBypassed(juce::AudioBuffer<float>& b, juce::MidiBuffer& m) {
    // Hosts that bypass through this callback get unmodified, zero-latency audio.
    m.clear();
    for (int ch=getTotalNumInputChannels(); ch<b.getNumChannels(); ++ch) b.clear(ch, 0, b.getNumSamples());
}
juce::AudioProcessorParameter* GlitchlineProcessor::getBypassParameter() const { return parameters.getParameter("bypass"); }
float GlitchlineProcessor::value(const char* id) const { return parameters.getRawParameterValue(id)->load(); }
void GlitchlineProcessor::setValue(const char* id, float v) {
    if (auto* p=parameters.getParameter(id)) { p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1(v)); p->endChangeGesture(); }
}
void GlitchlineProcessor::getStateInformation(juce::MemoryBlock& data) {
    if (auto xml=parameters.copyState().createXml()) copyXmlToBinary(*xml, data);
}
void GlitchlineProcessor::setStateInformation(const void* data, int bytes) {
    if (auto xml=getXmlFromBinary(data, bytes); xml && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}
const juce::StringArray& GlitchlineProcessor::presetNames() {
    static const juce::StringArray names{"01  Soft circuit", "02  Pocket sampler", "03  Broken console", "04  Folded metal", "05  Digital rust", "06  Total failure", "07  Clean slate"};
    return names;
}
std::array<float,15> GlitchlineProcessor::factoryValues(int index) {
    struct Preset { float drive,bits,rate,fold,bias,damage,speed,tone,mix,output; int mode; bool d,c,f,r; };
    static const Preset presets[] {
        {12,10,16000,0.25f,0,0.15f,12,18000,0.65f,-3,0,true,true,false,false},
        {3,8,11025,0,0,0,8,8500,0.85f,-2,0,true,true,false,false},
        {16,5,6800,0.2f,0,0.35f,24,12000,0.7f,-5,1,true,true,false,true},
        {5,12,24000,0.58f,0.12f,0.1f,17,14000,0.65f,-4,0,true,false,true,false},
        {20,7,14500,0.18f,-0.08f,0.45f,34,6500,0.6f,-5,2,true,true,false,true},
        {30,3,3200,0.8f,0.25f,0.85f,58,11000,0.55f,-7,1,true,true,true,true},
        {0,16,48000,0,0,0,12,20000,1,0,0,false,false,false,false}
    };
    const auto& p=presets[std::clamp(index,0,6)];
    return {p.drive,p.bits,p.rate,p.fold,p.bias,p.damage,p.speed,p.tone,p.mix,p.output,float(p.mode),float(p.d),float(p.c),float(p.f),float(p.r)};
}
void GlitchlineProcessor::loadPreset(int index) {
    const auto values=factoryValues(index);
    for (int i=0; i<15; ++i) setValue(ids[i], values[i]);
    parameters.state.setProperty("startingPreset",std::clamp(index,0,6),nullptr);
}
juce::AudioProcessorEditor* GlitchlineProcessor::createEditor() { return new GlitchlineEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GlitchlineProcessor(); }
