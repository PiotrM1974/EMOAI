#include "wifi_retry.hpp"
using iskra::WifiRetry;
constexpr bool recovery() {
    WifiRetry r;
    r.start(0);
    if(r.poll(0)!=WifiRetry::Action::Connect) return false;
    r.failed(10);
    if(r.poll(1000)!=WifiRetry::Action::None) return false;
    if(r.poll(2010)!=WifiRetry::Action::Connect) return false;
    // Missing disconnect event or DHCP completion must not strand the device.
    if(r.poll(62010)!=WifiRetry::Action::Disconnect) return false;
    r.failed(62011);
    if(r.poll(70011)!=WifiRetry::Action::Connect) return false;
    r.online();
    return r.poll(999999)==WifiRetry::Action::None;
}
static_assert(recovery(), "Wi-Fi must recover from rejected calls and missing events");
constexpr bool prolonged_outage() {
    WifiRetry r; r.start(0);
    for(unsigned i=0;i<100;++i) {
        const unsigned long long now=i*100000ULL;
        if(r.poll(now)!=WifiRetry::Action::Connect) return false;
        r.failed(now);
    }
    r.online(); r.failed(10000000);
    return r.poll(10001999)==WifiRetry::Action::None &&
           r.poll(10002000)==WifiRetry::Action::Connect;
}
static_assert(prolonged_outage(), "Retry forever, bounded backoff, reset after success");
constexpr bool bounded_and_no_double_backoff() {
    WifiRetry r; r.start(0);
    constexpr unsigned delays[]={2000,4000,8000,10000,10000};
    unsigned long long now=0;
    for(unsigned delay:delays) {
        if(r.poll(now)!=WifiRetry::Action::Connect) return false;
        r.failed(now);
        const auto scheduled=r.deadline;
        if(scheduled-now!=delay) return false;
        r.failed(now+1); // duplicate disconnect notification must not extend retry
        if(r.deadline!=scheduled) return false;
        now=scheduled;
    }
    return true;
}
static_assert(bounded_and_no_double_backoff(), "Retry cadence is capped at ten seconds without duplicate backoff");
