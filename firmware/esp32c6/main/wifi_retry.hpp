#pragma once
#include <cstdint>
namespace iskra {
// Owned by the application task. Network callbacks only publish notifications.
struct WifiRetry {
    enum class Action { None, Connect, Disconnect };
    enum class Phase { Stopped, Waiting, Connecting, Online };
    Phase phase=Phase::Stopped;
    uint64_t deadline=0;
    unsigned failures=0;
    constexpr void start(uint64_t now) { phase=Phase::Waiting; deadline=now; }
    constexpr void online() { phase=Phase::Online; failures=0; }
    constexpr void failed(uint64_t now) {
        // A DISCONNECTED event can follow our own timeout-driven disconnect.
        // Keep the already scheduled retry instead of doubling the backoff.
        if(phase==Phase::Waiting && now<deadline) return;
        const unsigned delay=failures<3 ? (2000U<<failures) : 10000U;
        if(failures<3) ++failures;
        phase=Phase::Waiting; deadline=now+delay;
    }
    constexpr void awaiting_ip(uint64_t now) { phase=Phase::Connecting; deadline=now+60000; }
    constexpr Action poll(uint64_t now) {
        if(now<deadline) return Action::None;
        if(phase==Phase::Waiting) { awaiting_ip(now); return Action::Connect; }
        if(phase==Phase::Connecting) { failed(now); return Action::Disconnect; }
        return Action::None;
    }
};
}
