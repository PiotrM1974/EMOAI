#pragma once
#include <atomic>
#include "esp_err.h"
#include "wifi_retry.hpp"
namespace iskra {
struct Settings {
    char ssid[33]{};
    char password[65]{};
    char api_key[256]{};
    char model[48]="gpt-realtime";
    bool proactive=true;
};
class DeviceConfig {
public:
    Settings settings;
    std::atomic<bool> connected{false}, restart_requested{false};
    bool setup=false;
    char setup_password[17]{};
    char csrf[33]{};
    esp_err_t start(bool force_setup);
    enum class NetworkEvent { None, Started, Linked, Offline, Online, LostIp, Stopped };
    std::atomic<NetworkEvent> network_event{NetworkEvent::None};
    WifiRetry wifi_retry;
    void tick_network(uint64_t now);
    bool time_ready() const;
    bool read_local_time(char (&date_time)[17]) const;
    bool quiet_now() const;
    int day_key() const;
};
}
