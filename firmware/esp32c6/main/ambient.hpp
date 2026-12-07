#pragma once
#include <cmath>
#include <stdint.h>
#include <stddef.h>
#include "interaction.hpp"

namespace iskra {
// Heuristic activity detector, NOT recognition of people, words or sound source.
// Call with consecutive 20 ms mono PCM16 frames. No audio is retained.
class AmbientDetector {
    float floor_ = 100.0f;
    unsigned warmup_ = 150;
    unsigned voiced_ = 0, window_ = 0;
    uint64_t last_noise_ = 0;
public:
    void reset_window() { voiced_ = window_ = 0; }
    Stimulus frame(const int16_t *pcm, size_t count, uint64_t now, bool enabled) {
        if (!pcm || count < 2) return Stimulus::None;
        if (!enabled) { reset_window(); return Stimulus::None; }
        uint64_t energy = 0;
        unsigned crossings = 0;
        for (size_t i = 0; i < count; ++i) {
            energy += int32_t(pcm[i]) * int32_t(pcm[i]);
            if (i && (pcm[i] >= 0) != (pcm[i-1] >= 0)) ++crossings;
        }
        const float rms = std::sqrt(float(energy) / count);
        if (warmup_) { --warmup_; floor_ = .98f * floor_ + .02f * rms; return Stimulus::None; }
        const float baseline = floor_;
        if (rms < baseline * 1.8f) floor_ = .995f * floor_ + .005f * rms;
        if (floor_ < 50) floor_ = 50;
        if (rms > 6000 && rms > baseline * 6 && now > last_noise_ + 10000) {
            last_noise_ = now; reset_window(); return Stimulus::LoudNoise;
        }
        const float zcr = float(crossings) / count;
        ++window_;
        if (rms > 500 && rms > baseline * 2.5f && zcr > .015f && zcr < .4f) ++voiced_;
        if (window_ >= 750) { // 15 s, at least 4 s activity resembling speech.
            bool candidate = voiced_ >= 200;
            reset_window();
            if (candidate) return Stimulus::SpeechActivity;
        }
        return Stimulus::None;
    }
};
}
