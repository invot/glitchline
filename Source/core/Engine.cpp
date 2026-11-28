#include "Engine.h"
#include <algorithm>
#include <cmath>

namespace gl {
namespace {
constexpr float pi = 3.14159265358979323846f;
float finite(float v, float fallback) { return std::isfinite(v) ? v : fallback; }
float limit(float v, float lo, float hi, float fallback) { return std::clamp(finite(v, fallback), lo, hi); }
float lerp(float a, float b, float t) { return a + t * (b - a); }
}
void Engine::prepare(double sampleRate) {
    sr = std::isfinite(sampleRate) ? std::clamp(sampleRate, 8000.0, 384000.0) : 48000.0;
    rampLength = std::max(1, int(sr * 0.02));
    reset();
}
void Engine::reset() {
    state = {}; phase = chaosPhase = 1; rng = 0x634c91a5u; mask = 0;
    initial = true; smoothing = 0;
}
void Engine::setSettings(const Settings& s) {
    std::array<float, count> next {
        limit(s.drive, 0, 36, 0), limit(s.bits, 2, 16, 16), limit(s.rate, 400, 48000, 48000),
        limit(s.fold, 0, 1, 0), limit(s.bias, -0.5f, 0.5f, 0), limit(s.damage, 0, 1, 0),
        limit(s.speed, 1, 80, 12), limit(s.tone, 800, 20000, 20000), limit(s.mix, 0, 1, 0),
        limit(s.output, -24, 6, 0), float(s.driveOn), float(s.crushOn), float(s.foldOn),
        float(s.corruptOn), float(s.bypass), float(s.mode == 0), float(s.mode == 1), float(s.mode == 2)
    };
    if (initial) { target = current = next; initial = false; return; }
    if (next == target) return;
    target = next;
    smoothing = rampLength;
    for (int i = 0; i < count; ++i) step[size_t(i)] = (target[size_t(i)] - current[size_t(i)]) / float(rampLength);
}
float Engine::random() {
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return float(rng >> 8) / 16777216.0f;
}
float Engine::wavefold(float x) {
    float p = std::fmod(x + 1.0f, 4.0f);
    if (p < 0) p += 4.0f;
    return 1.0f - std::abs(p - 2.0f);
}
void Engine::process(float* const* channels, int channelCount, int samples) {
    const int n = std::clamp(channelCount, 0, 2);
    if (n == 0 || samples <= 0) return;
    const float dcPole = std::exp(-2.0f * pi * 15.0f / float(sr));
    for (int i = 0; i < samples; ++i) {
        if (smoothing > 0) {
            for (int k = 0; k < count; ++k) current[size_t(k)] += step[size_t(k)];
            if (--smoothing == 0) current = target;
        }
        const auto& c = current;
        const float gain = std::pow(10.0f, c[drive] / 20.0f);
        const float levels = std::pow(2.0f, c[bits] - 1.0f);
        phase += std::min(1.0, double(c[rate]) / sr);
        const bool capture = phase >= 1;
        if (capture) phase -= std::floor(phase);
        chaosPhase += c[speed] / sr;
        if (chaosPhase >= 1) {
            chaosPhase -= std::floor(chaosPhase);
            // A new stereo-linked digital error word each event. Higher damage
            // reaches more significant bits; no audio is stored or replayed.
            const int highest = std::clamp(int(5 + c[damage] * 9), 5, 14);
            mask = random() < c[damage] ? (std::uint32_t(1) << highest) : 0;
            if (random() < c[damage] * 0.5f) mask |= 0x8000u;
        }
        const float lp = 1.0f - std::exp(-2.0f * pi * std::min(c[tone], float(sr * 0.45)) / float(sr));
        const float outGain = std::pow(10.0f, c[output] / 20.0f);
        for (int ch = 0; ch < n; ++ch) {
            auto& st = state[size_t(ch)];
            const float input = channels[ch][i];
            const float dry = std::isfinite(input) ? input : 0.0f;
            float x = std::clamp(dry, -16.0f, 16.0f);
            const float driven = x * gain;
            const float softValue = std::tanh(driven);
            const float hardValue = std::clamp(driven, -1.0f, 1.0f);
            const float fuzzValue = std::tanh(driven * (driven >= 0 ? 1.7f : 0.65f));
            const float shaped = c[soft] * softValue + c[hard] * hardValue + c[fuzz] * fuzzValue;
            x = lerp(x, shaped, c[driveOn] * std::min(1.0f, c[drive] / 0.1f));
            if (capture) st.held = x;
            const float crushed = std::round(st.held * levels) / levels;
            x = lerp(x, crushed, c[crushOn]);
            const float folded = wavefold(x * (1 + c[fold] * 7) + c[bias]) - wavefold(c[bias]);
            x = lerp(x, folded, c[foldOn] * std::min(1.0f, c[fold] / 0.001f));
            const auto word = std::uint32_t(std::clamp(int(std::clamp(x, -1.0f, 1.0f) * 32767), -32767, 32767)) & 0xffffu;
            const auto errorWord = (word ^ mask) & 0xffffu;
            const int signedWord = errorWord >= 32768u ? int(errorWord) - 65536 : int(errorWord);
            const float damaged = std::abs(x) > 0.0001f ? float(signedWord) / 32767.0f : x;
            x = lerp(x, damaged, c[corruptOn] * c[damage]);
            const float dc = x - st.dcIn + dcPole * st.dcOut;
            st.dcIn = x; st.dcOut = dc;
            x = lerp(x, dc, std::max(c[foldOn], c[driveOn] * c[fuzz]));
            st.filter += lp * (x - st.filter);
            x = lerp(st.filter, x, std::clamp((c[tone] - 19500.0f) / 500.0f, 0.0f, 1.0f));
            const float wet = lerp(dry, x, c[mix]) * outGain;
            const float safe = std::clamp(wet, -0.9772372f, 0.9772372f);
            channels[ch][i] = lerp(safe, dry, c[bypass]);
        }
    }
}
}
