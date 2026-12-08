#pragma once
#include <stdint.h>

namespace iskra {
enum class Mode { Ambient, Listening, Thinking, Speaking, FollowUp };
enum class Stimulus { None, LoudNoise, SpeechActivity, Idle, Touch, Motion, Shake };

// Monotonic milliseconds; all calls are serialized by the application task.
struct Interaction {
    Mode mode = Mode::Ambient;
    bool command_session = false;
    uint64_t deadline = 0;
    uint64_t suppress_until = 0;
    uint64_t last_contact = 0;
    uint64_t next_proactive = 0;
    uint64_t next_shake = 0;
    unsigned unsolicited_today = 0;
    bool proactive_counted = false;
    static constexpr unsigned proactive_daily_limit = 56; // 14 daytime hours / 15 min.
    int day_key = -1;

    constexpr void key(uint64_t now) {
        command_session = true;
        mode = Mode::Listening;
        deadline = now + 30000;
        last_contact = now;
    }
    constexpr bool accepts_commands() const {
        return command_session && (mode == Mode::Listening || mode == Mode::FollowUp);
    }
    constexpr bool can_upload(uint64_t now) const {
        return accepts_commands() && now >= suppress_until && (!deadline || now < deadline);
    }
    constexpr bool speech_start(uint64_t now) {
        if (deadline && now >= deadline) { close(now); return false; }
        if (!accepts_commands()) return false;
        mode = Mode::Listening;
        deadline = now + 60000; // Bound a stuck input/VAD turn.
        last_contact = now;
        return true;
    }
    constexpr void submitted() { if (command_session) { mode = Mode::Thinking; deadline = 0; } }
    constexpr void speaking() { mode = Mode::Speaking; deadline = 0; }
    // Must be called after the output queue AND hardware audio have drained.
    constexpr void playback_finished(uint64_t now) {
        // The caller already drained DMA with a guard. Do not lose the start
        // of a quick follow-up; extra suppression is only for ambient reactions.
        suppress_until = command_session ? now : now + 800;
        mode = command_session ? Mode::FollowUp : Mode::Ambient;
        deadline = command_session ? now + 10000 : 0;
    }
    constexpr void close(uint64_t now) {
        command_session = false; mode = Mode::Ambient; deadline = 0;
        suppress_until = now + 800;
    }
    constexpr bool tick(uint64_t now) {
        if (deadline && now >= deadline) { close(now); return true; }
        return false;
    }
    constexpr bool ambient_enabled(uint64_t now) const {
        return mode == Mode::Ambient && now >= suppress_until;
    }
    constexpr bool may_initiate(uint64_t now, bool enabled, bool quiet, bool connected, int today) {
        if (today != day_key) { day_key = today; unsolicited_today = 0; }
        return ambient_enabled(now) && enabled && !quiet && connected &&
            now >= next_proactive && unsolicited_today < proactive_daily_limit;
    }
    constexpr void initiated(uint64_t now) {
        // A failed request or stay_silent is not a spoken interruption.
        proactive_counted=false;
        next_proactive = now + 900000;
        mode = Mode::Thinking; command_session = false; deadline = 0;
    }
    constexpr bool may_react_to_shake(uint64_t now,bool enabled,bool quiet,bool connected) const {
        return ambient_enabled(now) && enabled && !quiet && connected && now>=next_shake;
    }
    constexpr void shake_initiated(uint64_t now) {
        next_shake=now+10000;
        mode=Mode::Thinking;command_session=false;deadline=0;
    }
    constexpr void proactive_audio_started(uint64_t now,uint32_t jitter=0){
        if(command_session||proactive_counted)return;
        proactive_counted=true;++unsolicited_today;
        next_proactive=now+900000+jitter%900001; // User-selected 15–30 minutes.
    }
};

constexpr bool verify_gate() {
    Interaction s;
    if (s.speech_start(1)) return false;
    s.key(1000); s.submitted(); s.speaking(); s.playback_finished(5000);
    if (!s.accepts_commands() || s.tick(14999)) return false;
    if (!s.speech_start(14999) || s.tick(15000)) return false;
    s.submitted(); s.playback_finished(20000);
    if (!s.tick(30000) || s.accepts_commands()) return false;
    s.initiated(40000); s.speaking(); s.playback_finished(45000);
    return !s.accepts_commands() && s.mode == Mode::Ambient;
}
static_assert(verify_gate(), "Physical key and follow-up gate regression");
}
