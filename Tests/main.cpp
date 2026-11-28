#include "core/Engine.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <limits>
#include <vector>
namespace {
int failures=0;
void check(bool ok,const char* name){std::printf("%s %s\n",ok?"[ok]":"[FAIL]",name);if(!ok)++failures;}
std::vector<float> render(gl::Settings settings,double sr=48000,int block=257,int channels=2){
    gl::Engine e;e.prepare(sr);e.setSettings(settings);
    const int total=int(sr*.3);std::vector<float> result;result.reserve(size_t(total));
    std::vector<float> l(size_t(block),0),r(size_t(block),0);float* data[]{l.data(),r.data()};
    for(int offset=0;offset<total;offset+=block){int n=std::min(block,total-offset);for(int i=0;i<n;++i)l[size_t(i)]=r[size_t(i)]=.31f*std::sin(float((offset+i)*6.283185307179586*997/sr));e.process(data,channels,n);result.insert(result.end(),l.begin(),l.begin()+n);}
    return result;
}
float diff(const std::vector<float>& a,const std::vector<float>& b){float x=0;for(size_t i=0;i<std::min(a.size(),b.size());++i)x+=std::abs(a[i]-b[i]);return x/float(a.size());}
}
int main(){
    gl::Settings clean;clean.driveOn=clean.crushOn=clean.foldOn=clean.corruptOn=false;clean.tone=20000;clean.output=0;clean.mix=1;
    auto dry=render(clean);bool exact=true;for(size_t i=0;i<dry.size();++i)exact=exact&&std::abs(dry[i]-.31f*std::sin(float(i*6.283185307179586*997/48000)))<1e-6;
    check(exact,"clean slate is transparent");
    auto bypass=clean;bypass.bypass=true;bypass.driveOn=bypass.crushOn=bypass.foldOn=bypass.corruptOn=true;bypass.output=6;
    check(diff(dry,render(bypass))<1e-7,"bypass is transparent with all effects active");
    for(int mode=0;mode<3;++mode){auto s=clean;s.driveOn=true;s.drive=24;s.mode=mode;check(diff(dry,render(s))>.05f,"drive character changes waveform");}
    auto s=clean;s.crushOn=true;s.bits=3;s.rate=48000;check(diff(dry,render(s))>.02f,"bit reduction changes amplitude resolution");
    auto coarse=render(s);bool quantized=true;for(float v:coarse)quantized=quantized&&std::abs(v*4-std::round(v*4))<1e-5;check(quantized,"3-bit output has expected quantization levels");
    s.bits=16;s.rate=3200;auto alias=render(s);int held=0;for(size_t i=1;i<alias.size();++i)if(alias[i]==alias[i-1])++held;check(held>int(alias.size()*.85),"sample-rate reduction holds samples");
    s=clean;s.foldOn=true;s.fold=.8f;check(diff(dry,render(s))>.1f,"wavefolder adds a distinct waveform");
    check(std::abs(gl::Engine::wavefold(.5f)-.5f)<1e-6&&std::abs(gl::Engine::wavefold(1.5f)-.5f)<1e-6,"wavefold reflects peaks correctly");
    s=clean;s.corruptOn=true;s.damage=1;s.speed=80;check(diff(dry,render(s))>.01f,"corruption changes digital sample words");
    auto a=render(s,48000,1),b=render(s,48000,511);check(diff(a,b)<1e-7,"DSP is invariant to host block size");
    for(double sr:{22050.,44100.,48000.,96000.,192000.})for(int mode=0;mode<3;++mode){s.driveOn=s.crushOn=s.foldOn=s.corruptOn=true;s.drive=36;s.bits=2;s.rate=400;s.fold=1;s.bias=.5;s.damage=1;s.speed=80;s.output=6;s.mode=mode;auto v=render(s,sr);bool ok=true;for(float x:v)ok=ok&&std::isfinite(x)&&std::abs(x)<=.977238f;check(ok,"extreme chain stays finite and sample-peak bounded");}
    gl::Engine e;e.prepare(48000);e.setSettings(s);std::array<float,1024> l{},r{};float* data[]{l.data(),r.data()};for(int i=0;i<10;++i)e.process(data,2,1024);check(std::all_of(l.begin(),l.end(),[](float x){return x==0;}),"silence stays silent under digital corruption");
    l.fill(.2f);r.fill(.2f);e.process(data,2,1024);check(l==r,"identical stereo channels stay phase coherent");
    auto bad=s;bad.drive=std::numeric_limits<float>::quiet_NaN();bad.rate=std::numeric_limits<float>::infinity();bad.output=bad.drive;e.setSettings(bad);l[0]=bad.drive;r[0]=bad.rate;e.process(data,2,1024);check(std::all_of(l.begin(),l.end(),[](float x){return std::isfinite(x);}),"non-finite controls and audio are contained");
    e.process(data,0,0);e.process(data,2,0);
    // Bypass changes are ramped over 20 ms rather than jumping at block edges.
    e.prepare(48000);e.setSettings(clean);l.fill(.2f);r.fill(.2f);e.process(data,2,1024);s=clean;s.output=-24;e.setSettings(s);l.fill(.2f);r.fill(.2f);e.process(data,2,1024);check(std::abs(l[0]-.2f)<.001f&&std::abs(l[1000]-.2f*std::pow(10.0f,-24.0f/20))<1e-5,"automation reaches target with a smooth ramp");
    std::printf("%d DSP failures\n",failures);return failures?1:0;
}
