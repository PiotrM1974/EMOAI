#include "response_policy.hpp"
using iskra::ResponsePolicy;
constexpr bool weather_face_effect_then_speech() {
    ResponsePolicy p;
    // Weather, then eyes, then decorative effect must not finish silently.
    for(unsigned i=0;i<3;++i)
        if(p.finish(true,false,false,true)!=ResponsePolicy::Next::Tools) return false;
    return p.finish(true,false,true,false)==ResponsePolicy::Next::Complete;
}
static_assert(weather_face_effect_then_speech(), "Weather and mimic tools must still lead to speech");
constexpr bool bounded_tools() {
    ResponsePolicy p;
    for(unsigned i=0;i<ResponsePolicy::max_rounds;++i)
        if(p.finish(true,false,false,true)!=ResponsePolicy::Next::Tools)return false;
    if(p.finish(true,false,false,true)!=ResponsePolicy::Next::SpeechOnly)return false;
    return p.finish(true,false,false,false)==ResponsePolicy::Next::Fault;
}
static_assert(bounded_tools(), "Tool loops end in one speech-only attempt, never silent success or infinite retry");
constexpr bool silence_rules() {
    ResponsePolicy p;
    if(p.finish(false,true,false,true)!=ResponsePolicy::Next::Complete)return false;
    p={};if(p.finish(true,true,false,false)!=ResponsePolicy::Next::SpeechOnly)return false;
    p={};return p.finish(false,false,false,false)==ResponsePolicy::Next::Complete;
}
static_assert(silence_rules(), "Spontaneous silence remains allowed; direct commands require speech");
constexpr bool weather_result_requires_new_answer() {
    ResponsePolicy p;
    // Fresh external data must lead directly to speech, even after a preamble.
    return p.finish(true,false,true,true,true)==ResponsePolicy::Next::SpeechOnly;
}
static_assert(weather_result_requires_new_answer(), "A fresh weather result needs a response even if preamble audio already played");
