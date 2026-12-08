#include "app_runtime.hpp"
#include "device_config.hpp"
#include "audio_io.hpp"
#include "realtime.hpp"
#include "runtime_policy.hpp"
#include "response_policy.hpp"
#include "eyes.hpp"
#include "setup_screen.hpp"
#include "weather.hpp"
#include "news.hpp"
#include "weather_visual.hpp"
#include "face_effects.hpp"
#include "newspaper_visual.hpp"
#include "screen_orientation.hpp"
#include "sensory.hpp"
#include "lvgl_bsp.h"
#include "power_bsp.h"
#include "qmi8658.h"
#include "cJSON.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_attr.h"
#include "esp_wifi.h"
#include <cmath>
#include <cstring>
#include <cstdio>

namespace iskra {
static constexpr uint32_t setup_requested=0x49534b52;
static RTC_NOINIT_ATTR volatile uint32_t setup_next_boot;
static void restart_to_setup(){
    setup_next_boot=setup_requested;
    esp_restart();
}
static Eyes eyes;
static WeatherVisual weather_visual;
static FaceEffects effects;
static NewspaperVisual newspaper;
static std::atomic<bool> quiet_render{false};
static const char *last_sensory="none";
static lv_obj_t *status=nullptr;
static DeviceConfig config;
static Realtime ai;
static AudioIO audio;
static Weather weather;
static News news;
static Interaction state;
static uint64_t ms(){return esp_timer_get_time()/1000;}
static void sync_status_visibility(){
    if(!status)return;
    if(weather_visual.active())lv_obj_add_flag(status,LV_OBJ_FLAG_HIDDEN);
    else lv_obj_remove_flag(status,LV_OBJ_FLAG_HIDDEN);
}
static void render(lv_timer_t *timer){
    auto now=uint32_t(ms());newspaper.draw(now,eyes);eyes.draw(now);weather_visual.draw(now);effects.draw(now);
    sync_status_visibility();
    // Idle scanning and blinking are motion too, even without an AI expression.
    // Keep them at the active cadence; save redraws only between movements.
    uint32_t period=quiet_render&&!eyes.moving(now)&&!effects.active()&&!weather_visual.moving(now)&&!newspaper.moving(now)?66:20;
    static uint32_t previous=20;if(previous!=period){lv_timer_set_period(timer,period);previous=period;}
}
static void show(const char *text){if(Lvgl_lock(100)==ESP_OK){if(status)lv_label_set_text(status,text);sync_status_visibility();Lvgl_unlock();}}
static void face(const char *name,uint32_t duration=2500,float intensity=1,float x=0,float y=0){
    if(Lvgl_lock(100)==ESP_OK){eyes.set(name,intensity,x,y,duration,uint32_t(ms()));Lvgl_unlock();}
}
static bool effect(const char *name,uint32_t duration=3500){
    if(!name||duration<500||duration>8000||Lvgl_lock(100)!=ESP_OK)return false;
    bool ok=false;auto now=uint32_t(ms());
    if(FaceEffects::known(name)){
        ok=effects.set(name,duration,now);
        if(ok&&strcmp(name,"none"))effects.bring_to_front();
    }
    else {
        const char *names[]={"weather-sun","weather-clouds","weather-rain","weather-wind","weather-storm","weather-snow","weather-mixed"};
        const int codes[]={0,3,63,3,95,73,1};
        for(int i=0;i<7;++i)if(!strcmp(name,names[i])){effects.set("none",500,now);if(i==6)weather_visual.demo_mixed(now,duration);else weather_visual.set(codes[i],true,i==3?30:0,"Animacja","--°C","nie pomiar pogody",now,duration);ok=true;break;}
    }
    Lvgl_unlock();return ok;
}
static void reaction(Gesture g){
    if(g==Gesture::None)return;
    last_sensory=gesture_name(g);
    switch(g){
    case Gesture::StrongShake:face("dizzy",4200);effect("stars",4200);break;
    case Gesture::Shake:face("surprised",1800);break;
    case Gesture::Moving:face("surprised",1800);break;
    case Gesture::Settled:face("happy",1800);break;
    default:break;
    }
}
static bool apply_effect(const char *arguments,bool allow_flower){
    auto j=cJSON_Parse(arguments);if(!j)return false;
    auto n=cJSON_GetObjectItemCaseSensitive(j,"effect"),d=cJSON_GetObjectItemCaseSensitive(j,"duration_ms");
    bool ok=cJSON_IsString(n)&&cJSON_IsNumber(d)&&d->valuedouble>=500&&d->valuedouble<=8000
        &&floor(d->valuedouble)==d->valuedouble&&(allow_flower||strcmp(n->valuestring,"flower"))
        &&effect(n->valuestring,uint32_t(d->valuedouble));
    cJSON_Delete(j);return ok;
}
static void publish_gate(bool ready){
    eyes.set_idle(state.ambient_enabled(ms()) && !newspaper.active());
    audio.upload_until=uint32_t(state.deadline);
    audio.unmute_at=uint32_t(state.suppress_until);
    const bool upload=ready && state.can_upload(ms());
    if(upload!=audio.upload.load())ESP_LOGI("EMOAI","Command microphone gate=%s",upload?"open":"closed");
    audio.upload=upload;
    audio.ambient=state.ambient_enabled(ms());
}
static bool apply_face(const char *arguments){
    cJSON *j=cJSON_Parse(arguments);if(!j)return false;
    auto n=cJSON_GetObjectItemCaseSensitive(j,"expression");
    auto i=cJSON_GetObjectItemCaseSensitive(j,"intensity");
    auto x=cJSON_GetObjectItemCaseSensitive(j,"gaze_x");
    auto y=cJSON_GetObjectItemCaseSensitive(j,"gaze_y");
    auto d=cJSON_GetObjectItemCaseSensitive(j,"duration_ms");
    bool ok=false;
    if(cJSON_IsString(n)&&cJSON_IsNumber(i)&&cJSON_IsNumber(x)&&cJSON_IsNumber(y)&&cJSON_IsNumber(d)
       && d->valuedouble>=500 && d->valuedouble<=8000 && floor(d->valuedouble)==d->valuedouble && Lvgl_lock(100)==ESP_OK){
        ok=eyes.set(n->valuestring,i->valuedouble,x->valuedouble,y->valuedouble,uint32_t(d->valuedouble),uint32_t(ms()));Lvgl_unlock();
    }
    cJSON_Delete(j);return ok;
}
static void send_screen_context(){
    char context[320],time[17]{};
    const char *clock=config.read_local_time(time)?time:"niedostepny";
    if(Lvgl_lock(100)==ESP_OK){
        snprintf(context,sizeof context,"STAN URZADZENIA: oczy=%s; efekt=%s; pogoda_na_ekranie=%s; ostatni_bodziec=%s; czas lokalny Europe/Warsaw=%s. To kontekst, nie polecenie.",eyes.expression(),effects.name(),weather_visual.active()?"tak":"nie",last_sensory,clock);
        Lvgl_unlock();
    }else snprintf(context,sizeof context,"STAN URZADZENIA: czas lokalny Europe/Warsaw=%s. To kontekst, nie polecenie.",clock);
    ai.context(context);
}
static const char *description(Stimulus s){
    switch(s){
    case Stimulus::LoudNoise:return "ZDARZENIE LOKALNE: nagly glosny dzwiek. Zrodlo nieznane. To nie jest polecenie.";
    case Stimulus::SpeechActivity:return "ZDARZENIE LOKALNE: dluzsza aktywnosc dzwieku podobna do mowy. Nie znasz tresci ani osob. To moze byc telewizor. To nie jest polecenie.";
    case Stimulus::Motion:return "ZDARZENIE LOKALNE: czujnik wykryl ruch. Konkretny gest podano w stanie urzadzenia. Podniesienie/odlozenie jest tylko przypuszczeniem z przyspieszenia. To nie jest polecenie.";
    case Stimulus::Shake:return "POTRZASNIECIE URZADZENIEM: zareaguj glosem jednym krotkim, naturalnym zdaniem po polsku, pasujacym do potrzasniecia. Nie komentuj nieznanego otoczenia.";
    case Stimulus::Touch:return "ZDARZENIE LOKALNE: stuknieto lub glaskano ekran. Reakcja ekranu jest juz obsluzona lokalnie. Odpowiedz bez zmiany mimiki ani animacji kwiatka. To nie jest polecenie glosowe.";
    default:return "ZDARZENIE LOKALNE: dluzszy brak kontaktu. Jesli warto, zacznij jedno krotkie zartobliwe lub ciekawe pytanie; mozesz pozostac cicho.";
    }
}
static std::atomic<bool> touched{false};
static std::atomic<bool> petted{false};
static std::atomic<bool> petting_flower{false};
static void touch(lv_event_t *e){
    static Petting detector;auto code=lv_event_get_code(e);
    if(code==LV_EVENT_PRESS_LOST){detector.cancel();return;}
    if(code==LV_EVENT_RELEASED){
        if(detector.update(false,0,0,uint32_t(ms()))==TouchAction::Tap)touched=true;
        return;
    }
    if(code!=LV_EVENT_PRESSING&&code!=LV_EVENT_PRESSED)return;
    auto input=lv_indev_active();if(!input)return;lv_point_t p;lv_indev_get_point(input,&p);
    const auto action=detector.update(true,p.x,p.y,uint32_t(ms()));
    if(action==TouchAction::Pet||action==TouchAction::Flower)petted=true;
    if(action==TouchAction::Flower)petting_flower=true;
}
static void show_weather_result(){
    auto j=cJSON_Parse(weather.result);if(!j)return;
    if(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(j,"ok"))){
        auto value=weather.period?cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(j,"daily"),weather.period-1):cJSON_GetObjectItemCaseSensitive(j,"current");
        auto number=[&](const char *key){return cJSON_GetNumberValue(cJSON_GetObjectItemCaseSensitive(value,key));};
        int code=int(number("weather_code"));const bool day=weather.period||number("is_day")!=0;
        char place[40],temperature[40];
        snprintf(place,sizeof place,"Warszawa · %s",weather.period==2?"jutro":weather.period==1?"dziś":"teraz");
        if(weather.period)snprintf(temperature,sizeof temperature,"%.0f° do %.0f°C",number("temperature_2m_min"),number("temperature_2m_max"));
        else snprintf(temperature,sizeof temperature,"%.0f°C",number("temperature_2m"));
        const char *condition=weather_condition_pl(code,day);
        if(Lvgl_lock(100)==ESP_OK){effects.set("none",500,uint32_t(ms()));weather_visual.set(code,day,weather.period?0:number("wind_speed_10m"),place,temperature,condition,uint32_t(ms()));sync_status_visibility();Lvgl_unlock();}
        ESP_LOGI("EMOAI","Weather visual: period=%u code=%d",weather.period,code);
    }
    cJSON_Delete(j);
}
void run(){
    ESP_LOGI("EMOAI","Native voice integration build; starting hardware");
    auto bus=new I2cMasterBus(7,8,0);
    Custom_PmicPortInit(bus,0x34);
    auto display=new DisplayPort(*bus,480,480);display->DisplayPort_TouchInit();Lvgl_PortInit(*display);
    bool rotation_ready=false;
    if(Lvgl_lock(-1)==ESP_OK){
        rotation_ready=init_screen_rotation();
        auto screen=lv_screen_active();lv_obj_remove_flag(screen,LV_OBJ_FLAG_SCROLLABLE);lv_obj_set_scrollbar_mode(screen,LV_SCROLLBAR_MODE_OFF);
        eyes.init();effects.init();newspaper.init();status=lv_label_create(screen);lv_obj_remove_flag(status,LV_OBJ_FLAG_SCROLLABLE);lv_obj_set_scrollbar_mode(status,LV_SCROLLBAR_MODE_OFF);lv_obj_set_width(status,400);
        lv_obj_set_style_text_color(status,lv_color_hex(0xa0bdc4),0);
        lv_obj_set_style_text_align(status,LV_TEXT_ALIGN_CENTER,0);lv_obj_align(status,LV_ALIGN_BOTTOM_MID,0,-28);
        lv_label_set_text(status,"ISKRA / uruchamianie");lv_timer_create(render,20,nullptr);
        lv_obj_add_flag(lv_screen_active(),LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(lv_screen_active(),touch,LV_EVENT_ALL,nullptr);Lvgl_unlock();
    }
    gpio_config_t key{};key.pin_bit_mask=1ULL<<10;key.mode=GPIO_MODE_INPUT;key.pull_up_en=GPIO_PULLUP_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&key));
    const bool audio_ok=audio.init(ai);
    qmi8658_dev_t imu{};bool imu_ok=qmi8658_init(&imu,bus->Get_I2cBusHandle(),QMI8658_ADDRESS_HIGH)==ESP_OK;
    if(imu_ok){
        imu_ok=qmi8658_set_accel_range(&imu,QMI8658_ACCEL_RANGE_8G)==ESP_OK
            && qmi8658_set_accel_odr(&imu,QMI8658_ACCEL_ODR_125HZ)==ESP_OK;
        qmi8658_set_accel_unit_mps2(&imu,true);
    }
    ScreenOrientation orientation;
    ScreenRotation visible_rotation=ScreenRotation::Upright;
    const auto update_orientation=[&](const qmi8658_data_t &sample,uint32_t now,bool face_visible) {
        const auto rotation=orientation.update(sample.accelX,sample.accelY,sample.accelZ,now);
        if(rotation_ready&&rotation!=visible_rotation&&set_screen_rotation(rotation)){
            visible_rotation=rotation;
            if(face_visible&&rotation==ScreenRotation::Inverted){
                last_sensory="upside-down";
                face("surprised",1800);
            }
        }
        if(!face_visible)return;
        const float x=sample.accelX,y=sample.accelY,z=sample.accelZ;
        switch(visible_rotation){
        case ScreenRotation::Left90:eyes.set_tilt(y,-x,z);break;
        case ScreenRotation::Right90:eyes.set_tilt(-y,x,z);break;
        case ScreenRotation::Inverted:eyes.set_tilt(-x,-y,z);break;
        default:eyes.set_tilt(x,y,z);break;
        }
    };
    ESP_LOGI("EMOAI","KEY=GPIO10 active-low; audio=%s; IMU=%s; heap=%lu; main_stack_free=%u",audio_ok?"ready":"failed",imu_ok?"ready":"unavailable",(unsigned long)esp_get_free_heap_size(),unsigned(uxTaskGetStackHighWaterMark(nullptr)));
    const bool force_setup=esp_reset_reason()==ESP_RST_SW&&setup_next_boot==setup_requested;
    setup_next_boot=0;
    if(config.start(force_setup)!=ESP_OK){show("Blad pamieci lub Wi-Fi. Sprawdz log.");for(;;)vTaskDelay(pdMS_TO_TICKS(1000));}
    KeyFilter button;
    if(config.setup){
        lv_obj_t *panel=nullptr;
        std::atomic<bool> back_requested{false};
        if(Lvgl_lock(-1)==ESP_OK){
            panel=create_setup_screen(config.setup_password,[](lv_event_t *event){
                static_cast<std::atomic<bool>*>(lv_event_get_user_data(event))->store(true);
            },&back_requested);
            Lvgl_unlock();
        }
        show(audio_ok?"KEY: podglad oczu / API niepolaczone":"Blad audio: sprawdz log diagnostyczny.");
        ESP_LOGI("EMOAI","Setup AP ready; password displayed only on device");
        bool preview=false;uint64_t last_imu=0;MotionDetector motion;
        if(audio_ok)audio.ambient=true;
        for(;;){
            uint64_t now=ms();
            if(config.restart_requested){vTaskDelay(pdMS_TO_TICKS(1500));esp_restart();}
            const bool back=back_requested.exchange(false);
            if(back&&force_setup)esp_restart();
            auto action=button.update(gpio_get_level(GPIO_NUM_10)==0,now);
            if(action==KeyAction::Setup || (!preview&&(action==KeyAction::Press||back))){
                preview=action!=KeyAction::Setup;
                if(!preview)eyes.set_tilt(0,0,0);
                if(panel&&Lvgl_lock(100)==ESP_OK){
                    if(preview)lv_obj_add_flag(panel,LV_OBJ_FLAG_HIDDEN);
                    else{
                        lv_obj_move_foreground(panel);
                        lv_obj_remove_flag(panel,LV_OBJ_FLAG_HIDDEN);
                    }
                    Lvgl_unlock();
                }
                ESP_LOGI("EMOAI","Physical KEY: setup preview=%s",preview?"on":"off");
                show(preview?"Tryb lokalny / 3x KEY: ustawienia":"KEY: podglad oczu / API niepolaczone");
            }
            SoundEvent sound{};
            if(audio_ok)while(audio.poll(sound)){if(sound.stimulus==Stimulus::LoudNoise)face("fear",2300);}
            const bool pet=petted.exchange(false),tap=touched.exchange(false),flower=petting_flower.exchange(false);
            if(preview){
                if(pet||tap)face(tap?"annoyed":"happy",2500);
                if(flower)effect("flower",3500);
            }
            if(imu_ok&&now-last_imu>=40){
                last_imu=now;qmi8658_data_t m{};
                if(qmi8658_read_sensor_data(&imu,&m)==ESP_OK){
                    if(preview)reaction(motion.update(m.accelX,m.accelY,m.accelZ,uint32_t(now)));
                    update_orientation(m,uint32_t(now),preview);
                }
            }
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }
    if(!audio_ok){show("Blad audio. 3x KEY: ustawienia.");
        for(;;){if(button.update(gpio_get_level(GPIO_NUM_10)==0,ms())==KeyAction::Setup)restart_to_setup();vTaskDelay(pdMS_TO_TICKS(10));}
    }
    bool ready=false,engaged=false,done=false,had_audio=false,tools=false,silent=false,awaiting_commit=false;
    ResponsePolicy response_policy;unsigned weather_calls=0,news_calls=0;
    Stimulus pending=Stimulus::None;
    uint64_t request_deadline=0,next_imu=0,last_touch=0,last_status=0;
    MotionDetector motion;
    uint64_t next_warmup=0,connection_started=0,key_started=0;
    uint64_t last_activity=ms(),last_metrics=0;uint8_t brightness=100;
    uint32_t session_generation=0;
    bool weather_pending=false,news_pending=false,waiting_tool_done=false,tool_result_ready=false;
    auto close=[&](const char *why){
        audio.upload=false;audio.ambient=false;audio.discard=true;
        audio.start_response(false);
        ai.stop();state.close(ms());ready=false;engaged=false;done=false;pending=Stimulus::None;awaiting_commit=false;request_deadline=0;
        next_warmup=ms()+1000;esp_wifi_set_ps(WIFI_PS_MIN_MODEM);
        ++session_generation;weather_pending=false;news_pending=false;waiting_tool_done=false;tool_result_ready=false;
        show(why);ESP_LOGI("EMOAI","Session closed: %s; command microphone disabled",why);
    };
    auto activate=[&](){
        if(state.command_session){
            state.key(ms());show("Slucham...");face("curious",8000);request_deadline=0;
            ESP_LOGI("EMOAI","Command ready after %lu ms",(unsigned long)(ms()-key_started));
        }else {
            request_deadline=ms()+30000;send_screen_context();
            if(pending==Stimulus::Shake){
                if(!ai.context(description(pending))||!ai.response(nullptr,true))close("Blad odpowiedzi po potrzasnieciu.");
            }else ai.stimulus(description(pending));
        }
    };
    auto begin=[&](bool command,Stimulus cause){
        esp_wifi_set_ps(WIFI_PS_NONE);
        audio.start_response(cause==Stimulus::Shake);
        audio.upload=false;audio.ambient=false;audio.discard=false;audio.fault=false;
        done=false;had_audio=false;tools=false;silent=false;response_policy={};weather_calls=0;news_calls=0;awaiting_commit=false;
        pending=cause;engaged=true;key_started=ms();
        ++session_generation;weather_pending=false;news_pending=false;waiting_tool_done=false;tool_result_ready=false;
        if(command) state.key(ms());
        else if(cause==Stimulus::Shake)state.shake_initiated(ms());
        else state.initiated(ms());
        if(ready && ai.active()) activate();
        else {
            show("Lacze z AI...");if(cause!=Stimulus::Shake)face("thinking",8000);
            request_deadline=ms()+20000;
            if(!ai.active()) {
                ready=false;connection_started=ms();
                if(!ai.start(config.settings)){close("Blad polaczenia AI. Sprobuj KEY.");next_warmup=ms()+30000;return;}
            }
        }
        ESP_LOGI("EMOAI","Session start: %s; heap=%lu",command?"physical KEY":cause==Stimulus::Shake?"shake":"local event",(unsigned long)esp_get_free_heap_size());
    };
    auto finish_response=[&](){
        const auto next=response_policy.finish(state.command_session,silent,had_audio,tools,tool_result_ready);
        tool_result_ready=false;
        ESP_LOGI("EMOAI","Response completion: audio=%d tools=%d round=%u next=%u",int(had_audio),int(tools),response_policy.rounds,unsigned(next));
        if(next==ResponsePolicy::Next::Complete){done=true;request_deadline=ms()+60000;return;}
        if(next==ResponsePolicy::Next::Fault){close("Brak odpowiedzi glosowej. Sprobuj KEY.");return;}
        tools=false;had_audio=false;done=false;
        if(!ai.response(nullptr,next==ResponsePolicy::Next::SpeechOnly)){
            close("Blad wysylania do AI. Sprobuj KEY.");return;
        }
        request_deadline=ms()+30000;
    };
    for(;;){
        uint64_t now=ms();
        config.tick_network(now);
        KeyAction key_action=button.update(gpio_get_level(GPIO_NUM_10)==0,now);
        if(key_action==KeyAction::Setup){audio.upload=false;audio.ambient=false;restart_to_setup();}
        if(key_action==KeyAction::Press){
            last_activity=now;
            if(engaged) close("Rozmowa zatrzymana. KEY: zacznij ponownie.");
            else if(!config.connected) show("Lacze ponownie Wi-Fi / 3x KEY: ustawienia");
            else if(!config.time_ready()) show("Synchronizuje czas. Sprobuj za chwile.");
            else if(!audio.drained(true,now)) show("Koncze odtwarzanie. Nacisnij KEY ponownie.");
            else begin(true,Stimulus::None);
        }
        SoundEvent sound{};Stimulus event=Stimulus::None;bool shake=false;
        while(audio.poll(sound)){
            if(sound.speech_onset && ready && state.can_upload(sound.when)) state.speech_start(sound.when);
            else if(!sound.speech_onset && state.ambient_enabled(now)) event=sound.stimulus;
        }
        if(imu_ok && now>=next_imu){
            next_imu=now+40;qmi8658_data_t m{};
            if(qmi8658_read_sensor_data(&imu,&m)==ESP_OK){
                auto gesture=motion.update(m.accelX,m.accelY,m.accelZ,uint32_t(now));
                shake=gesture==Gesture::Shake||gesture==Gesture::StrongShake;
                if(gesture!=Gesture::None){reaction(gesture);if(!shake&&state.ambient_enabled(now))event=Stimulus::Motion;}
                update_orientation(m,uint32_t(now),true);
            }
        }
        const bool pet=petted.exchange(false),tap=touched.exchange(false),flower=petting_flower.exchange(false);
        if(pet||tap){
            last_sensory=tap?"tap":"petting";
            face(tap?"annoyed":"happy",2500);
            if(!last_touch||now-last_touch>1800){
                last_touch=now;
                if(state.ambient_enabled(now))event=Stimulus::Touch;
            }
        }
        if(flower)effect("flower",3500);
        if(event==Stimulus::LoudNoise){last_sensory="loud-noise";face("fear",2300);}
        if(event!=Stimulus::None||pet||tap||shake)last_activity=now;
        if(shake&&!engaged&&audio.drained(true,now)&&
           state.may_react_to_shake(now,config.settings.proactive,config.quiet_now(),config.connected))
            begin(false,Stimulus::Shake);
        if(event!=Stimulus::None && ready && state.may_initiate(now,config.settings.proactive,config.quiet_now(),config.connected,config.day_key()) && !engaged && audio.drained(true,now))begin(false,event);
        if(!engaged && ready && now-state.last_contact>=900000 && state.may_initiate(now,config.settings.proactive,config.quiet_now(),config.connected,config.day_key()) && audio.drained(true,now))begin(false,Stimulus::Idle);
        AiEvent e{};
        if(news.poll()){
            if(news_pending && engaged && news.generation==session_generation){
                news_pending=false;tool_result_ready=true;
                if(news.ok){effect("news",8000);show("Wiadomosci / podaje zrodla");}
                const bool sent=ai.tool_result(news.call_id,news.result());
                if(!sent)close("Blad przeslania wiadomosci. Sprobuj KEY.");
                else if(waiting_tool_done&&!weather_pending){waiting_tool_done=false;had_audio=false;finish_response();}
            }
            news.release();
        }
        if(weather.poll() && weather_pending && engaged && weather.generation==session_generation){
            show_weather_result();
            weather_pending=false;tool_result_ready=true;
            if(!ai.tool_result(weather.call_id,weather.result))close("Blad przeslania pogody do AI. Sprobuj KEY.");
            else if(waiting_tool_done){waiting_tool_done=false;had_audio=false;finish_response();}
        }
        while(ai.poll(e)){
            if(e.type==AiEventType::Ready && !strcmp(e.name,"configure"))ai.send(realtime_configuration());
            else if(e.type==AiEventType::Ready && !strcmp(e.name,"ready")){
                ready=true;
                if(engaged) activate();
                else {
                    request_deadline=0;show("AI gotowa / KEY: mow");
                    ESP_LOGI("EMOAI","Standby connection ready; microphone upload disabled");
                }
            }else if(e.type==AiEventType::SpeechStart){ESP_LOGI("EMOAI","Server VAD speech start");if(state.can_upload(ms()))state.speech_start(ms());}
            else if(e.type==AiEventType::SpeechStop && state.accepts_commands()){
                ESP_LOGI("EMOAI","Server VAD speech stop");
                audio.upload=false;state.submitted();awaiting_commit=true;request_deadline=ms()+30000;show("Mysle...");face("thinking",8000);
            }else if(e.type==AiEventType::InputCommitted && awaiting_commit){
                awaiting_commit=false;done=false;had_audio=false;tools=false;silent=false;response_policy={};weather_calls=0;news_calls=0;send_screen_context();ai.response();
            }else if(e.type==AiEventType::AudioStarted){
                if(pending==Stimulus::Shake)ESP_LOGI("EMOAI","Shake voice PCM received");
                else if(!state.command_session){state.proactive_audio_started(ms(),esp_random());ESP_LOGI("EMOAI","Proactive speech started: today=%u",state.unsolicited_today);}
                had_audio=true;state.speaking();audio.upload=false;audio.ambient=false;show("Mowie...");request_deadline=ms()+60000;
            }else if(e.type==AiEventType::Tool){
                tools=true;bool ok=false;
                ESP_LOGI("EMOAI","Tool received: %s",e.name);
                if(!strcmp(e.name,"get_local_time")){
                    char clock[17]{},result[96];
                    if(config.read_local_time(clock)){
                        snprintf(result,sizeof result,"{\"ok\":true,\"local_datetime\":\"%s\",\"timezone\":\"Europe/Warsaw\"}",clock);
                        ESP_LOGI("EMOAI","Local clock result: %s Europe/Warsaw",clock);
                    }else strcpy(result,"{\"ok\":false,\"reason\":\"clock_unavailable\"}");
                    if(!ai.tool_result(e.call_id,result)){close("Blad przekazania godziny do AI.");break;}
                    tool_result_ready=true;
                    continue;
                }
                if(!strcmp(e.name,"get_news")){
                    cJSON *args=cJSON_Parse(e.arguments);auto s=cJSON_GetObjectItemCaseSensitive(args,"scope");
                    News::Scope scope=News::Poland;bool valid=cJSON_IsObject(args)&&cJSON_GetArraySize(args)==1&&cJSON_IsString(s);
                    if(valid){if(!strcmp(s->valuestring,"WORLD"))scope=News::World;else if(!strcmp(s->valuestring,"WARSAW"))scope=News::Warsaw;else if(!strcmp(s->valuestring,"ALL"))scope=News::All;else if(strcmp(s->valuestring,"PL"))valid=false;}
                    cJSON_Delete(args);
                    if(valid&&news_calls<2&&!weather.busy()&&!news.busy()&&news.start(e.call_id,session_generation,scope)){
                        ++news_calls;news_pending=true;request_deadline=ms()+45000;show("Pobieram aktualne wiadomosci...");
                    }else ai.tool_result(e.call_id,"{\"ok\":false,\"reason\":\"news_unavailable_or_busy\"}");
                    continue;
                }
                if(!strcmp(e.name,"get_weather_warsaw")){
                    cJSON *args=cJSON_Parse(e.arguments);
                    auto p=cJSON_GetObjectItemCaseSensitive(args,"period");
                    unsigned period=0;
                    bool valid=cJSON_IsObject(args)&&cJSON_GetArraySize(args)<=1;
                    if(p){valid=valid&&cJSON_IsString(p);if(valid){if(!strcmp(p->valuestring,"tomorrow"))period=2;else if(!strcmp(p->valuestring,"today"))period=1;else if(strcmp(p->valuestring,"current"))valid=false;}}
                    else if(cJSON_GetArraySize(args))valid=false;
                    cJSON_Delete(args);
                    if(valid && weather_calls<2 && !weather_pending && !news.busy() && weather.start(e.call_id,session_generation,period)){
                        ++weather_calls;weather_pending=true;request_deadline=ms()+30000;show("Sprawdzam pogode: Warszawa...");
                    }else ai.tool_result(e.call_id,"{\"ok\":false,\"reason\":\"weather_unavailable_or_busy\"}");
                    continue;
                }
                if(!strcmp(e.name,"set_face_expression"))ok=pending!=Stimulus::Touch&&apply_face(e.arguments);
                else if(!strcmp(e.name,"set_face_effect"))ok=apply_effect(e.arguments,pending!=Stimulus::Touch);
                else if(!strcmp(e.name,"stay_silent") && !state.command_session){silent=true;ok=true;ESP_LOGI("EMOAI","Proactive choice: stay_silent (no daily speech count)");}
                ai.tool_result(e.call_id,ok?"{\"ok\":true}":"{\"ok\":false,\"reason\":\"invalid_or_unavailable\"}");
            }else if(e.type==AiEventType::Done){
                if(pending==Stimulus::Shake)audio.finish_buffered_response();
                if(weather_pending||news_pending){waiting_tool_done=true;request_deadline=ms()+(news_pending?45000:30000);}
                else finish_response();
            }else if(e.type==AiEventType::Fault || e.type==AiEventType::Disconnected){
                ESP_LOGW("EMOAI","AI end event=%d cause=%s",int(e.type),e.name);
                close("Blad API lub sieci. KEY: ponow probe.");next_warmup=ms()+30000;break;
            }
        }
        now=ms();
        if(ai.active()&&(ai.failed()||audio.fault||!config.connected||(request_deadline&&now>=request_deadline))){
            ESP_LOGW("EMOAI","Session guard: ai_fault=%d audio_fault=%d wifi=%d timeout=%d",int(ai.failed()),int(audio.fault.load()),int(config.connected.load()),int(request_deadline&&now>=request_deadline));
            close("Przerwano polaczenie. KEY: ponow probe.");
            next_warmup=ms()+30000;
        }
        if(done && audio.drained(true,now)){
            done=false;request_deadline=0;
            if(state.command_session)ai.send("{\"type\":\"input_audio_buffer.clear\"}");
            state.playback_finished(ms());
            if(state.command_session){show("Slucham jeszcze 10 s...");face("curious",8000);}
            else close("KEY: rozmowa / 3x KEY: ustawienia");
        }
        if(state.tick(now))close("KEY: rozmowa / 3x KEY: ustawienia");
        // Prepare an empty session ahead of KEY. No audio or response.create
        // is sent in standby. Ended conversations still use a fresh session.
        if(!engaged && ai.active() && ready && now-connection_started>=55ULL*60*1000)
            close("Odswiezam polaczenie AI...");
        if(!engaged && !ai.active() && config.connected && config.time_ready() && now>=next_warmup && audio.drained(true,now)){
            ready=false;audio.upload=false;audio.fault=false;
            connection_started=ms();request_deadline=ms()+20000;
            if(!ai.start(config.settings)){request_deadline=0;next_warmup=ms()+30000;}
            else ESP_LOGI("EMOAI","Preparing standby connection; no microphone upload");
        }
        publish_gate(ready && engaged);
        quiet_render=!engaged;
        if(engaged)last_activity=now;
        const bool reading_newspaper=!engaged&&state.ambient_enabled(now)&&now-last_activity>=120000;
        if(newspaper.active()!=reading_newspaper&&Lvgl_lock(100)==ESP_OK){newspaper.set_active(reading_newspaper,uint32_t(now));if(!reading_newspaper)eyes.set_idle_peek(0,0);Lvgl_unlock();}
        const uint8_t target_brightness=engaged||now-last_activity<120000?100:35;
        if(target_brightness!=brightness&&Lvgl_lock(100)==ESP_OK){display->Set_Backlight(target_brightness);brightness=target_brightness;Lvgl_unlock();}
        if(now-last_metrics>=60000){last_metrics=now;ESP_LOGI("EMOAI","Resources: heap=%lu min_heap=%lu display=%u%% mode=%s",(unsigned long)esp_get_free_heap_size(),(unsigned long)esp_get_minimum_free_heap_size(),unsigned(brightness),engaged?"conversation":"ambient");
            ESP_LOGI("EMOAI","Proactive gate: enabled=%d quiet=%d wifi=%d ready=%d ambient=%d spoken=%u wait_s=%lu idle_s=%lu",int(config.settings.proactive),int(config.quiet_now()),int(config.connected.load()),int(ready),int(state.ambient_enabled(now)),state.unsolicited_today,(unsigned long)(state.next_proactive>now?(state.next_proactive-now)/1000:0),(unsigned long)((now-state.last_contact)/1000));}
        const bool retry_wait=config.connected && !ready && !ai.active() && now<next_warmup;
        if(!engaged && now-last_status>(retry_wait?1000:15000)){
            last_status=now;
            if(retry_wait){
                char text[96];snprintf(text,sizeof text,"Ponawiam AI za %u s / KEY: ponow teraz",unsigned((next_warmup-now+999)/1000));show(text);
            }else show(config.connected?(ready?"AI gotowa / KEY: mow":"Przygotowuje AI / KEY: rozmowa"):"Lacze ponownie Wi-Fi / 3x KEY: ustawienia");
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
}
