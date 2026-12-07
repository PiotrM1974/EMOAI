#include "runtime_policy.hpp"
using namespace iskra;
constexpr bool key_test() {
    KeyFilter k;
    if(k.update(true,0)!=KeyAction::None) return false;
    k.update(false,10); k.update(true,20); k.update(true,60);
    k.update(false,100);
    if(k.update(false,140)!=KeyAction::Press) return false;
    k.update(true,200); k.update(true,240);
    if(k.update(true,3240)!=KeyAction::Setup) return false;
    if(k.update(true,4000)!=KeyAction::None) return false;
    k.update(false,4100);
    return k.update(false,4140)==KeyAction::None;
}
static_assert(key_test(),"KEY must debounce, emit one short press, and suppress press after setup hold");
static_assert(valid_token("sk-example123"),"API token ASCII syntax");
static_assert(!valid_token("sk-example\r\nInjected: yes"),"Reject header injection");
static_assert(!valid_token(""),"Reject empty token");
static_assert(playback_drained(true,0,false,1000,1200),"Drain after guard");
static_assert(!playback_drained(false,0,false,1000,1200),"Wait for response done");
static_assert(!playback_drained(true,480,false,1000,1200),"Wait for queued PCM");
static_assert(!playback_drained(true,0,true,1000,1200),"Wait for codec write");
static_assert(!playback_drained(true,0,false,1000,1059),"Wait for DMA drain");
