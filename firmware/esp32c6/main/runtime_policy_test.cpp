#include "runtime_policy.hpp"
using namespace iskra;
constexpr KeyAction short_click(KeyFilter &key,uint64_t start) {
    key.update(true,start);
    key.update(true,start+40);
    key.update(false,start+80);
    return key.update(false,start+120);
}
constexpr bool single_key_test() {
    KeyFilter k;
    if(k.update(true,0)!=KeyAction::None) return false;
    k.update(false,10); k.update(true,20); k.update(true,60);
    k.update(false,100);
    if(k.update(false,140)!=KeyAction::None) return false;
    if(k.update(false,499)!=KeyAction::None) return false;
    if(k.update(false,500)!=KeyAction::Press) return false;
    return k.update(false,501)==KeyAction::None;
}
constexpr bool triple_key_test() {
    KeyFilter k;
    if(short_click(k,0)!=KeyAction::None) return false;
    if(k.update(true,470)!=KeyAction::None || k.update(true,510)!=KeyAction::None) return false;
    k.update(false,550);
    if(k.update(false,590)!=KeyAction::None) return false;
    if(short_click(k,690)!=KeyAction::Setup) return false;
    return k.update(false,1200)==KeyAction::None;
}
constexpr bool double_key_test() {
    KeyFilter k;
    if(short_click(k,0)!=KeyAction::None || short_click(k,200)!=KeyAction::None) return false;
    if(k.update(false,680)!=KeyAction::None) return false;
    if(short_click(k,800)!=KeyAction::None) return false;
    return k.update(false,1280)==KeyAction::Press;
}
constexpr bool held_key_test() {
    KeyFilter k;
    if(short_click(k,0)!=KeyAction::None || short_click(k,200)!=KeyAction::None) return false;
    k.update(true,350); k.update(true,390);
    if(k.update(true,4000)!=KeyAction::None) return false;
    k.update(false,4100);
    if(k.update(false,4140)!=KeyAction::None) return false;
    return k.update(false,5000)==KeyAction::None;
}
static_assert(single_key_test(),"One debounced KEY click emits Press once after the click window");
static_assert(triple_key_test(),"Three quick KEY clicks emit only Setup, even when the next press debounces past the window");
static_assert(double_key_test(),"Two clicks expire without a command or carrying into the next gesture");
static_assert(held_key_test(),"A held KEY counts as neither a click nor a setup request");
static_assert(!wall_clock_ready(0),"An unset clock must never be reported as current time");
static_assert(!wall_clock_ready(1704067200),"A stale clock before the supported epoch must be rejected");
static_assert(wall_clock_ready(1796640000),"A synchronized clock can be supplied to the AI");
static_assert(valid_token("sk-example123"),"API token ASCII syntax");
static_assert(!valid_token("sk-example\r\nInjected: yes"),"Reject header injection");
static_assert(!valid_token(""),"Reject empty token");
static_assert(playback_drained(true,0,false,1000,1200),"Drain after guard");
static_assert(!playback_drained(false,0,false,1000,1200),"Wait for response done");
static_assert(!playback_drained(true,480,false,1000,1200),"Wait for queued PCM");
static_assert(!playback_drained(true,0,true,1000,1200),"Wait for codec write");
static_assert(!playback_drained(true,0,false,1000,1059),"Wait for DMA drain");

constexpr bool shake_pcm_rebuffers_after_gap(){
    BufferedPlayback pcm;
    if(pcm.may_read(384,false)||pcm.may_read(10559,false)) return false;
    if(!pcm.may_read(10560,false)||!pcm.may_read(960,false)) return false;
    if(pcm.may_read(400,false)||pcm.underruns!=1) return false;
    if(pcm.may_read(4800,false)||!pcm.may_read(10560,false)) return false;
    return pcm.may_read(200,true)&&!pcm.may_read(0,true);
}
static_assert(shake_pcm_rebuffers_after_gap(),"A shake response must buffer before starting or resuming instead of playing isolated PCM bursts");
constexpr bool short_shake_pcm_plays_on_completion(){
    BufferedPlayback pcm;
    return !pcm.may_read(600,false)&&pcm.may_read(600,true)&&!pcm.may_read(0,true)&&pcm.underruns==0;
}
static_assert(short_shake_pcm_plays_on_completion(),"A finished response shorter than the prebuffer must still be played");
