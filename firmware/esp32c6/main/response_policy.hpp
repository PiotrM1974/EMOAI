#pragma once
namespace iskra {
struct ResponsePolicy {
    enum class Next { Complete, Tools, SpeechOnly, Fault };
    static constexpr unsigned max_rounds=4;
    unsigned rounds=0;
    bool speech_only=false;
    constexpr Next finish(bool command,bool silent,bool audio,bool tools,bool fresh_result=false) {
        if((silent&&!command)||(audio&&!fresh_result)) return Next::Complete;
        if(speech_only) return Next::Fault;
        // Fresh external data is ready: answer now instead of spending more
        // model turns on optional tools before speaking.
        if(fresh_result) { speech_only=true; return Next::SpeechOnly; }
        if(tools && rounds<max_rounds) { ++rounds; return Next::Tools; }
        if(command || tools) { speech_only=true; return Next::SpeechOnly; }
        return Next::Complete;
    }
};
}
