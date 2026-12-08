#pragma once
#include <atomic>
#include "freertos/FreeRTOS.h"
#include "freertos/stream_buffer.h"
#include "freertos/queue.h"
#include "realtime.hpp"
#include "interaction.hpp"
namespace iskra {
struct SoundEvent { Stimulus stimulus; uint64_t when; bool speech_onset; };
class AudioIO {
    enum class PlaybackMode { Immediate, Buffered, BufferedComplete };
    std::atomic<PlaybackMode> playback_mode_{PlaybackMode::Immediate};
    Realtime *ai_=nullptr;
    void *microphone_=nullptr,*speaker_=nullptr;
    static void capture(void *arg);
    static void playback(void *arg);
public:
    StreamBufferHandle_t output=nullptr;
    QueueHandle_t events=nullptr;
    std::atomic<bool> upload{false}, ambient{false}, writing{false}, fault{false}, discard{false};
    std::atomic<uint32_t> upload_until{0}, unmute_at{0}, last_write{0};
    bool init(Realtime &ai);
    void start_response(bool buffered) {
        playback_mode_=buffered?PlaybackMode::Buffered:PlaybackMode::Immediate;
    }
    void finish_buffered_response() { playback_mode_=PlaybackMode::BufferedComplete; }
    bool poll(SoundEvent &e) {return xQueueReceive(events,&e,0)==pdTRUE;}
    bool drained(bool response_done,uint64_t now) const;
};
}
