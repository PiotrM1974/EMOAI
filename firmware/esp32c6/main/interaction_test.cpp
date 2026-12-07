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
    s.unsolicited_today=3;
    if (s.may_initiate(9900000,true,false,true,1)) return false;
    return s.may_initiate(9900000,true,false,true,2);
}
static_assert(quiet_and_limits(), "Proactivity must honor quiet time and limits");
