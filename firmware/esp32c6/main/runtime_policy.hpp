#pragma once
#include <stdint.h>
#include <stddef.h>
namespace iskra {
enum class KeyAction { None, Press, Setup };
struct KeyFilter {
    static constexpr uint64_t debounce_ms=40, click_gap_ms=400, max_press_ms=500;
    bool raw=false, stable=false;
    uint64_t changed=0, pressed=0, last_release=0;
    unsigned clicks=0;

    constexpr KeyAction update(bool down,uint64_t now) {
        if(down!=raw) { raw=down; changed=now; }
        // A second press that started in time still counts while it debounces.
        if(!stable && clicks && now-last_release>=click_gap_ms &&
           (!raw || changed-last_release>=click_gap_ms)) {
            const bool single=clicks==1;
            clicks=0;
            if(single) return KeyAction::Press;
        }
        if(raw==stable || now-changed<debounce_ms) return KeyAction::None;

        stable=raw;
        if(stable) {
            pressed=changed;
            return KeyAction::None;
        }
        if(changed-pressed>=max_press_ms) {
            clicks=0;
            return KeyAction::None;
        }
        last_release=changed;
        if(++clicks<3) return KeyAction::None;
        clicks=0;
        return KeyAction::Setup;
    }
};
// An ESP32 without a synchronized wall clock starts near the Unix epoch.
constexpr bool wall_clock_ready(int64_t epoch_seconds) {
    return epoch_seconds>=1735689600; // 2025-01-01 00:00 UTC
}
constexpr bool valid_token(const char *s) {
    if(!s || !*s) return false;
    for(size_t i=0;s[i];++i) if(s[i]<33 || s[i]>126 || i>=255) return false;
    return true;
}
struct BufferedPlayback {
    static constexpr size_t frame_bytes=480*sizeof(int16_t);
    static constexpr size_t start_bytes=frame_bytes*11; // 220 ms at 24 kHz mono.
    bool playing=false;
    unsigned underruns=0;

    constexpr bool may_read(size_t queued,bool response_done) {
        if(response_done) return queued!=0;
        if(playing&&queued<frame_bytes) {
            playing=false;
            ++underruns;
        }
        if(queued>=start_bytes) playing=true;
        return playing;
    }
};
// Official codec uses 6 x 240 DMA frames at 24 kHz (60 ms). Playback task
// continuously writes zeros when idle; 200 ms also covers task scheduling.
constexpr bool playback_drained(bool done,size_t queued,bool writing,uint64_t last,uint64_t now) {
    return done && !queued && !writing && now>=last+200;
}
}
