// Compile-only constexpr regression tests; not linked into firmware.
#include "interaction.hpp"
using iskra::Interaction;
constexpr bool expired_followup() {
    Interaction s;
    s.key(1000); s.submitted(); s.speaking(); s.playback_finished(5000);
    return !s.speech_start(15000) && !s.accepts_commands();
}
static_assert(expired_followup(), "Expired follow-up must reject speech even before tick");
constexpr bool proactive_gate() {
    Interaction s;
    s.initiated(1800000); s.speaking(); s.playback_finished(1805000);
    return !s.speech_start(1805500) && !s.ambient_enabled(1805500)
        && s.ambient_enabled(1805800);
}
static_assert(proactive_gate(), "Spontaneous speech must suppress echo without opening commands");
constexpr bool quiet_and_limits() {
    Interaction s;
    if (s.may_initiate(1800000,true,true,true,1)) return false;
    if (s.may_initiate(1800000,true,false,false,1)) return false;
    if (!s.may_initiate(1800000,true,false,true,1)) return false;
    s.initiated(1800000); s.playback_finished(1801000);
    if (s.may_initiate(1802000,true,false,true,1)) return false;
    s.unsolicited_today=Interaction::proactive_daily_limit;
    if (s.may_initiate(9900000,true,false,true,1)) return false;
    return s.may_initiate(9900000,true,false,true,2);
}
static_assert(quiet_and_limits(), "Proactivity must honor quiet time and limits");
constexpr bool silent_attempt_not_counted(){
    Interaction s;s.may_initiate(0,true,false,true,1);
    s.initiated(900000);s.close(901000);
    if(s.unsolicited_today!=0||s.may_initiate(1799999,true,false,true,1))return false;
    if(!s.may_initiate(1800000,true,false,true,1))return false;
    s.initiated(1800000);s.proactive_audio_started(1801000,900000);
    if(s.unsolicited_today!=1||s.next_proactive!=3601000)return false;
    s.proactive_audio_started(1802000,0);
    if(s.unsolicited_today!=1)return false;
    s.close(1803000);s.key(1804000);s.proactive_audio_started(1805000);
    return s.unsolicited_today==1;
}
static_assert(silent_attempt_not_counted(),"Silent/failed attempts must not consume daily speech count; no duplicate audio counting");

constexpr bool shake_voice_gate(){
    Interaction s;
    if(!s.may_initiate(1000,true,false,true,1)) return false;
    s.initiated(1000);s.proactive_audio_started(1100);s.close(2000);
    if(s.may_initiate(3000,true,false,true,1)) return false;
    if(!s.may_react_to_shake(3000,true,false,true)) return false;
    s.shake_initiated(3000);
    if(s.can_upload(3000)||s.may_react_to_shake(3000,true,false,true)) return false;
    s.close(4000);
    return !s.may_react_to_shake(12999,true,false,true)
        && !s.may_react_to_shake(13000,true,true,true)
        && !s.may_react_to_shake(13000,false,false,true)
        && !s.may_react_to_shake(13000,true,false,false)
        && s.may_react_to_shake(13000,true,false,true)
        && s.unsolicited_today==1 && s.next_proactive==901100;
}
static_assert(shake_voice_gate(),"A shake has its own cooldown, respects quiet and network, and never opens commands");

constexpr bool full_followup_window_after_hardware_drain() {
    Interaction s;
    s.key(1000); s.submitted(); s.speaking(); s.playback_finished(5000);
    return s.can_upload(5000) && s.can_upload(14999) && !s.can_upload(15000);
}
static_assert(full_followup_window_after_hardware_drain(), "After hardware drain the whole 10 seconds must accept speech");

constexpr bool standby_connection_does_not_authorize_audio() {
    Interaction s;
    // Transport may already be ready, but only KEY grants command permission.
    if(s.can_upload(10000) || s.speech_start(10000)) return false;
    s.key(10001);
    if(!s.can_upload(10001)) return false;
    s.submitted();s.speaking();s.playback_finished(12000);
    if(!s.can_upload(21999) || s.can_upload(22000)) return false;
    s.tick(22000);
    return !s.can_upload(23000) && !s.speech_start(23000);
}
static_assert(standby_connection_does_not_authorize_audio(), "A ready transport must never bypass KEY or extend 10 seconds");

constexpr bool every_answer_reopens_full_followup() {
    Interaction s;s.key(1000);
    for(unsigned turn=0;turn<4;++turn){
        const uint64_t end=5000+turn*20000;
        s.submitted();s.speaking();s.playback_finished(end);
        if(!s.command_session || !s.can_upload(end) || !s.can_upload(end+9999) || s.can_upload(end+10000))return false;
        if(turn<3 && !s.speech_start(end+9000))return false;
    }
    s.tick(75000);
    if(s.can_upload(75000))return false;
    s.initiated(80000);s.speaking();s.playback_finished(82000);
    return !s.can_upload(82000) && !s.speech_start(83000);
}
static_assert(every_answer_reopens_full_followup(), "Every commanded answer grants a fresh 10 seconds; spontaneous speech never does");

constexpr bool hundred_turn_conversation() {
    Interaction s;s.key(1000);
    for(unsigned turn=0;turn<100;++turn) {
        const uint64_t end=5000+turn*20000;
        s.submitted();s.speaking();s.playback_finished(end);
        if(!s.command_session || !s.can_upload(end+9999) || s.can_upload(end+10000))return false;
        if(turn<99 && !s.speech_start(end+9999))return false;
    }
    s.tick(1995000);
    return !s.can_upload(1995000) && !s.command_session;
}
static_assert(hundred_turn_conversation(), "100 turns must retain fresh follow-up windows and close only after silence");
