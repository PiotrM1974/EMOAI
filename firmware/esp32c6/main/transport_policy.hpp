#pragma once
#include <cstddef>
namespace iskra {
struct TransportPolicy {
    // Hardware regression: 100 ms failed on ordinary 1327-byte microphone
    // frames. Restore the earlier 500 ms poll allowance, retaining bounded
    // blocking socket writes and higher-priority control-frame handling.
    static constexpr int socket_write_ms=250, poll_ms=500;
    static constexpr int control_lock_ms=10000, websocket_priority=7;
    static constexpr size_t fragment_bytes=2048, max_message_bytes=8192;
    // WS checks writability, then writes a header and payload via TLS.
    // Nominal sizing only: mbedTLS may perform several positive partial socket
    // writes per record. SO_SNDTIMEO is not an aggregate wall-clock deadline.
    static constexpr int nominal_write_budget(size_t bytes) {
        return int((bytes+fragment_bytes-1)/fragment_bytes)*(3*poll_ms+2*socket_write_ms);
    }
};
static_assert(TransportPolicy::nominal_write_budget(TransportPolicy::max_message_bytes)<TransportPolicy::control_lock_ms,
              "Control wait must exceed nominal multi-fragment budget; hardware validation still required");
}
