#pragma once
#include <array>
#include <cstdint>

namespace gl {
struct Settings {
    float drive = 12, bits = 10, rate = 16000, fold = 0.25f, bias = 0;
    float damage = 0.15f, speed = 12, tone = 18000, mix = 0.65f, output = -3;
    int mode = 0;
    bool driveOn = true, crushOn = true, foldOn = false, corruptOn = false, bypass = false;
};

// Fixed-size, allocation-free, stereo-linked DSP. No look-ahead or audio delay line.
class Engine {
public:
    void prepare(double sampleRate);
    void reset();
    void setSettings(const Settings& settings);
    void process(float* const* channels, int channelCount, int samples);
    static float wavefold(float x);
private:
    enum Index { drive, bits, rate, fold, bias, damage, speed, tone, mix, output,
                 driveOn, crushOn, foldOn, corruptOn, bypass, soft, hard, fuzz, count };
    std::array<float, count> current{}, target{}, step{};
    struct Channel { float held = 0, filter = 0, dcIn = 0, dcOut = 0; };
    std::array<Channel, 2> state{};
    double sr = 48000, phase = 1, chaosPhase = 1;
    std::uint32_t rng = 0x634c91a5u, mask = 0;
    int smoothing = 0, rampLength = 960;
    bool initial = true;
    float random();
};
}
