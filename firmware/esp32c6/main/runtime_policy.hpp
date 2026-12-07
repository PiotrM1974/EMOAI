#pragma once
#include <stdint.h>
#include <stddef.h>
namespace iskra {
enum class KeyAction { None, Press, Setup };
struct KeyFilter {
    bool raw=false, stable=false, long_sent=false;
    uint64_t changed=0, pressed=0;
    constexpr KeyAction update(bool down,uint64_t now) {
        if(down!=raw) { raw=down; changed=now; }
        if(raw!=stable && now-changed>=40) {
            stable=raw;
            if(stable) { pressed=now; long_sent=false; }
            else if(!long_sent) return KeyAction::Press;
        }
        if(stable && !long_sent && now-pressed>=3000) {
            long_sent=true; return KeyAction::Setup;
        }
        return KeyAction::None;
    }
};
constexpr bool valid_token(const char *s) {
    if(!s || !*s) return false;
    for(size_t i=0;s[i];++i) if(s[i]<33 || s[i]>126 || i>=255) return false;
    return true;
}
// Official codec uses 6 x 240 DMA frames at 24 kHz (60 ms). Playback task
// continuously writes zeros when idle; 200 ms also covers task scheduling.
constexpr bool playback_drained(bool done,size_t queued,bool writing,uint64_t last,uint64_t now) {
    return done && !queued && !writing && now>=last+200;
}
}
