#include "audio_io.hpp"
#include "ambient.hpp"
#include "runtime_policy.hpp"
#include "codec_board.h"
#include "codec_init.h"
#include "power_bsp.h"
#include "esp_timer.h"
#include "esp_log.h"
#include <cstring>
#include <cmath>
namespace iskra {
static uint64_t ms() {return esp_timer_get_time()/1000;}
static constexpr size_t output_buffer_bytes=16384;
static_assert(BufferedPlayback::start_bytes<output_buffer_bytes,"The complete prebuffer must fit in the speaker queue");
bool AudioIO::init(Realtime &ai) {
    ai_=&ai;
    output=xStreamBufferCreate(output_buffer_bytes,1);events=xQueueCreate(8,sizeof(SoundEvent));
    if(!output || !events || !ai.init(output)) return false;
    set_codec_board_type("C6_AMOLED_2_16");
    codec_init_cfg_t cfg{};cfg.in_mode=CODEC_I2S_MODE_TDM;cfg.out_mode=CODEC_I2S_MODE_TDM;
    cfg.in_use_tdm=false;cfg.reuse_dev=false;
    if(init_codec(&cfg)!=0) return false;
    speaker_=get_playback_handle();microphone_=get_record_handle();
    if(!speaker_ || !microphone_) return false;
    esp_codec_dev_sample_info_t fs{};fs.sample_rate=24000;fs.channel=2;fs.bits_per_sample=16;
    if(esp_codec_dev_open(speaker_,&fs)!=ESP_CODEC_DEV_OK || esp_codec_dev_open(microphone_,&fs)!=ESP_CODEC_DEV_OK) return false;
    // Board schematic: AXP2101 ALDO2 drives NS4150B PA_CTRL (not an ESP GPIO).
    if(esp_codec_dev_set_out_vol(speaker_,100)!=ESP_CODEC_DEV_OK) return false;
    Axp2101_SetAldo2(1);
    if(esp_codec_dev_set_in_gain(microphone_,24)!=ESP_CODEC_DEV_OK)return false;
    ESP_LOGI("EMOAI","Microphone requested gain=24 dB channel=first; codec wrapper does not verify register writes");
    ESP_LOGI("EMOAI","Speaker volume=100; amplifier ALDO2 enabled");
    // PCM buffers alone use 2880 bytes; codec calls and ESP logging also need
    // stack. A real response exhausted the former 4096-byte allocation.
    // Keep the 20 ms speaker feed ahead of the LVGL task (priority 10).
    if(xTaskCreate(playback,"iskra_speaker",8192,this,11,nullptr)!=pdPASS) return false;
    if(xTaskCreate(capture,"iskra_mic",8192,this,6,nullptr)!=pdPASS) return false;
    ESP_LOGI("EMOAI","Audio ready: PCM24k stereo hardware, mono API; no recordings stored");
    return true;
}
void AudioIO::capture(void *arg) {
    auto self=static_cast<AudioIO*>(arg);AmbientDetector detector;
    int16_t stereo[960],mono[480]; bool onset_sent=false;unsigned onset_frames=0;
    uint64_t previous_read=0,metrics_at=0;int64_t left_energy=0,right_energy=0;
    unsigned metric_samples=0,peak_left=0,peak_right=0,clipped=0,max_gap=0,gaps=0;
    for(;;) {
        if(esp_codec_dev_read(self->microphone_,stereo,sizeof stereo)!=ESP_CODEC_DEV_OK) {
            self->fault=true;vTaskDelay(pdMS_TO_TICKS(100));continue;
        }
        int64_t energy=0;
        // Use the first physical microphone channel. Mixing microphones before
        // phase/delay calibration could cancel the voice.
        for(size_t i=0;i<480;++i) {mono[i]=stereo[i*2];energy+=int32_t(mono[i])*int32_t(mono[i]);}
        const uint64_t now=ms();const uint32_t now32=now;
        bool allowed=self->upload && int32_t(now32-self->upload_until.load())<0 && int32_t(now32-self->unmute_at.load())>=0;
        if(allowed) {
            if(previous_read){const unsigned gap=unsigned(now-previous_read);if(gap>max_gap)max_gap=gap;if(gap>60)++gaps;}
            previous_read=now;if(!metrics_at)metrics_at=now;
            for(size_t i=0;i<480;++i){int l=stereo[i*2],r=stereo[i*2+1];left_energy+=int64_t(l)*l;right_energy+=int64_t(r)*r;
                unsigned al=unsigned(l<0?-l:l),ar=unsigned(r<0?-r:r);if(al>peak_left)peak_left=al;if(ar>peak_right)peak_right=ar;if(al>=32760||ar>=32760)++clipped;}
            metric_samples+=480;
            if(now-metrics_at>=1000){
                ESP_LOGI("EMOAI","Mic levels: left_rms=%u right_rms=%u left_peak=%u right_peak=%u clipped=%u max_read_gap_ms=%u gaps_over_60ms=%u",unsigned(std::sqrt(double(left_energy)/metric_samples)),unsigned(std::sqrt(double(right_energy)/metric_samples)),peak_left,peak_right,clipped,max_gap,gaps);
                metrics_at=now;left_energy=right_energy=0;metric_samples=peak_left=peak_right=clipped=max_gap=gaps=0;
            }
            if(!onset_sent && energy/480>600*600) {
                if(++onset_frames>=2) {
                    SoundEvent e{Stimulus::None,now,true};
                    if(xQueueSend(self->events,&e,0)==pdTRUE){onset_sent=true;ESP_LOGI("EMOAI","Mic local onset detected");}
                }
            } else if(!onset_sent) onset_frames=0;
            if(!self->ai_->append(mono,480)) self->fault=true;
        } else {onset_sent=false;onset_frames=0;previous_read=metrics_at=0;left_energy=right_energy=0;metric_samples=peak_left=peak_right=clipped=max_gap=gaps=0;}
        auto stimulus=detector.frame(mono,480,now,self->ambient && !self->upload);
        if(stimulus!=Stimulus::None) {SoundEvent e{stimulus,now,false};xQueueSend(self->events,&e,0);}
    }
}
void AudioIO::playback(void *arg) {
    auto self=static_cast<AudioIO*>(arg);int16_t mono[480],stereo[960];
    static_assert(sizeof mono==BufferedPlayback::frame_bytes,"The buffering policy must use the speaker frame size");
    bool announced=false;
    BufferedPlayback buffered_pcm;
    for(;;) {
        self->writing=true;
        const auto mode=self->playback_mode_.load();
        const bool buffered=mode!=PlaybackMode::Immediate&&!self->discard;
        const size_t queued=buffered?xStreamBufferBytesAvailable(self->output):0;
        if(!buffered) buffered_pcm={};
        const unsigned underruns_before=buffered_pcm.underruns;
        size_t bytes=0;
        if(!buffered||buffered_pcm.may_read(queued,mode==PlaybackMode::BufferedComplete))
            bytes=xStreamBufferReceive(self->output,mono,sizeof mono,0);
        bool real=bytes && !self->discard;
        if(self->discard) announced=false;
        if(!real) self->writing=false;
        memset(stereo,0,sizeof stereo);
        if(real) for(size_t i=0;i<bytes/2;++i) stereo[i*2]=stereo[i*2+1]=mono[i];
        int result=esp_codec_dev_write(self->speaker_,stereo,real?bytes*2:sizeof stereo);
        if(buffered_pcm.underruns!=underruns_before)
            ESP_LOGW("EMOAI","Shake PCM buffer depleted: queued=%u interruptions=%u",unsigned(queued),buffered_pcm.underruns);
        if(real && !announced) {
            int peak=0;for(size_t i=0;i<bytes/2;++i){int v=mono[i];if(v<0)v=-v;if(v>peak)peak=v;}
            ESP_LOGI("EMOAI","Speaker first PCM: bytes=%u peak=%d driver_result=%d stack_free=%u",unsigned(bytes),peak,result,unsigned(uxTaskGetStackHighWaterMark(nullptr)));
            if(buffered)ESP_LOGI("EMOAI","Shake PCM playback started: queued=%u",unsigned(queued));
            announced=true;
        }
        if(result!=ESP_CODEC_DEV_OK) {
            self->fault=true;vTaskDelay(pdMS_TO_TICKS(20));
        }
        if(real) self->last_write=uint32_t(ms());
        self->writing=false;
        // Gives the application a stable chance to observe the completed write;
        // DMA continues playing. Empty writes feed silence, never repeat speech.
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}
bool AudioIO::drained(bool done,uint64_t now) const {
    // Order matters: once response.done is observed there are no new producers.
    // Read last_write AFTER writing, so a just-finished final DMA submission
    // cannot be combined with a stale timestamp (argument order is unspecified).
    const size_t queued=xStreamBufferBytesAvailable(output);
    const bool busy=writing.load();
    const uint32_t last=last_write.load();
    return playback_drained(done,queued,busy,last,uint32_t(now));
}
}
