#pragma once
#include <atomic>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/stream_buffer.h"
#include "esp_websocket_client.h"
#include "device_config.hpp"
#include "pcm_base64.hpp"
namespace iskra {
enum class AiEventType { Ready, SpeechStart, SpeechStop, InputCommitted, Done, Tool, Fault, Disconnected, AudioStarted };
struct AiEvent {
    AiEventType type{};
    char name[40]{};
    char call_id[96]{};
    char arguments[512]{};
};
class Realtime {
    esp_websocket_client_handle_t ws_=nullptr;
    esp_transport_handle_t tls_transport_=nullptr, ws_transport_=nullptr;
    SemaphoreHandle_t send_lock_=nullptr;
    QueueHandle_t events_=nullptr;
    StreamBufferHandle_t audio_=nullptr;
    char *rx_=nullptr;
    size_t rx_size_=0;
    bool rx_message_=false;
    bool audio_announced_=false;
    bool rx_audio_=false,rx_audio_closed_=false,rx_audio_escape_=false;
    PcmBase64 decoder_{};
    int16_t pcm_chunk_[192]{};
    size_t pcm_samples_=0;
    void stream_audio(const char *data,size_t length);
    void flush_audio();
    std::atomic<bool> connected_{false}, fault_{false};
    void post(AiEventType type,const char *name=nullptr);
    void message(const char *json);
    static void callback(void *arg,esp_event_base_t,int32_t id,void *data);
public:
    bool init(StreamBufferHandle_t audio);
    bool start(const Settings &settings);
    void stop();
    bool send(const char *json);
    bool append(const int16_t *mono,size_t samples);
    bool response(const char *instructions=nullptr,bool speech_only=false);
    bool stimulus(const char *description);
    bool context(const char *description);
    bool tool_result(const char *call_id,const char *result);
    bool poll(AiEvent &event) { return xQueueReceive(events_,&event,0)==pdTRUE; }
    bool failed() const { return fault_; }
    bool active() const { return ws_!=nullptr; } // application task only
};
const char *realtime_configuration();
}
