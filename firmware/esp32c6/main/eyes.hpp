#pragma once
#include "lvgl.h"
#include "esp_random.h"
#include <cmath>
#include <cstring>
#include <atomic>
#include <cstdint>

namespace iskra {
class Eyes {
    lv_obj_t *eye_[2]{}, *lid_[2]{};
    char expression_[24] = "neutral";
    uint32_t until_ = 0, started_=0, blink_at_ = 2000, blink_end_ = 0;
    float gaze_x_ = 0, gaze_y_ = 0, intensity_ = 1;
    std::atomic<bool> idle_allowed_{true};
    std::atomic<int16_t> peek_lift_{0},peek_gaze_{0};
    uint32_t scan_at_=1000,scan_started_=0,scan_duration_=240;
    float idle_x_=0,idle_y_=0,from_x_=0,from_y_=0,target_x_=0,target_y_=0;
    bool was_idle_=false,double_blink_=false;
    static bool known(const char *s) {
        const char *names[] = {"neutral","curious","happy","surprised","annoyed","sad","sleepy","dizzy","fear","skeptical","thinking","amused","embarrassed","disbelief","playful","bored","wink"};
        for (auto n : names) if (!strcmp(n,s)) return true;
        return false;
    }
public:
    const char *expression()const{return expression_;}
    bool active()const{return until_!=0;}
    bool moving(uint32_t now)const {
        return active() || int32_t(blink_end_-now)>0 ||
            peek_lift_.load()!=0 || peek_gaze_.load()!=0 ||
            (was_idle_ && uint32_t(now-scan_started_)<scan_duration_);
    }
    void set_idle(bool allowed){idle_allowed_=allowed;}
    void set_idle_peek(int16_t lift,int16_t gaze){
        if (lift < 0) lift = 0;
        if (lift > 130) lift = 130;
        if (gaze < -16) gaze = -16;
        if (gaze > 16) gaze = 16;
        peek_lift_ = lift;
        peek_gaze_ = gaze;
    }
    void init() {
        auto screen = lv_screen_active();
        lv_obj_set_style_bg_color(screen, lv_color_black(), 0);
        lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
        for (int i=0;i<2;++i) {
            eye_[i] = lv_obj_create(screen);
            lv_obj_remove_style_all(eye_[i]);
            lv_obj_remove_flag(eye_[i],LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_bg_color(eye_[i],lv_color_hex(0x54eaff),0);
            lv_obj_set_style_bg_opa(eye_[i],LV_OPA_COVER,0);
            lv_obj_set_style_radius(eye_[i],24,0);
            lid_[i] = lv_obj_create(screen);
            lv_obj_remove_style_all(lid_[i]);
            lv_obj_remove_flag(lid_[i],LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_bg_color(lid_[i],lv_color_black(),0);
            lv_obj_set_style_bg_opa(lid_[i],LV_OPA_COVER,0);
        }
    }
    bool set(const char *name, float intensity, float x, float y, uint32_t duration, uint32_t now) {
        if (!name || !known(name) || !std::isfinite(intensity) || !std::isfinite(x) || !std::isfinite(y) ||
            intensity<0 || intensity>1 || x < -1 || x>1 || y < -1 || y>1 || duration<500 || duration>8000) return false;
        strncpy(expression_,name,sizeof(expression_)-1);
        intensity_=intensity; gaze_x_=x*26; gaze_y_=y*20; started_=now;until_=now+duration;
        // A deliberate expression/gaze takes priority over autonomous idle motion.
        idle_x_=idle_y_=0;was_idle_=false;
        return true;
    }
    void draw(uint32_t now) {
        if (until_ && int32_t(now-until_) >= 0) { strcpy(expression_,"neutral"); until_=0; gaze_x_=gaze_y_=0; }
        const bool idle=idle_allowed_.load() && !until_;
        if(idle){
            if(!was_idle_){scan_at_=now+600;scan_started_=now;idle_x_=idle_y_=from_x_=from_y_=target_x_=target_y_=0;}
            if(int32_t(now-scan_at_)>=0){
                from_x_=idle_x_;from_y_=idle_y_;scan_started_=now;
                const uint32_t choice=esp_random();
                target_x_=choice%4==0?0:float(int(choice%53)-26);
                target_y_=choice%4==0?0:float(int((choice>>8)%25)-12);
                scan_duration_=200+(choice>>16)%180;
                scan_at_=now+1800+(choice>>12)%2800;
            }
            float t=float(uint32_t(now-scan_started_))/scan_duration_;if(t>1)t=1;
            t=t*t*(3-2*t);
            idle_x_=from_x_+(target_x_-from_x_)*t;idle_y_=from_y_+(target_y_-from_y_)*t;
        }else {idle_x_=idle_y_=0;from_x_=from_y_=target_x_=target_y_=0;}
        was_idle_=idle;
        if(int32_t(now-blink_at_)>=0){
            blink_end_=now+180;
            if(!double_blink_ && esp_random()%6==0){double_blink_=true;blink_at_=now+310;}
            else {double_blink_=false;blink_at_=now+2500+esp_random()%4000;}
        }
        float closing=0;
        if(int32_t(blink_end_-now)>0){
            const uint32_t elapsed=180-uint32_t(blink_end_-now);
            closing=elapsed<55?float(elapsed)/55:elapsed<85?1:1-float(elapsed-85)/95;
            closing=closing*closing*(3-2*closing);
        }
        const int peek_lift=peek_lift_.load(),peek_gaze=peek_gaze_.load();
        for (int i=0;i<2;++i) {
            float w=86,h=108,x=142+i*196+gaze_x_+idle_x_+peek_gaze,y=236+gaze_y_+idle_y_-peek_lift;
            if(idle){float breath=std::sin(now*.0016f);h+=2*breath;w+=.8f*breath;y+=1.2f*breath;}
            int lid=0; bool right=i==1;
            if (!strcmp(expression_,"curious")) { h=right?125:100; y-=6; }
            if (!strcmp(expression_,"happy") || !strcmp(expression_,"amused")) { h=38; y-=10; }
            if (!strcmp(expression_,"amused")) {y+=5*std::sin(now*.022f);w=94;}
            if (!strcmp(expression_,"surprised") || !strcmp(expression_,"fear")) { w=104; h=145; if (!strcmp(expression_,"fear")) x+=3*std::sin(now*.055f); }
            if (!strcmp(expression_,"annoyed") || !strcmp(expression_,"skeptical")) { h=right?65:90; lid=22; }
            if (!strcmp(expression_,"skeptical")) {h=right?49:124;lid=right?16:0;x-=12;}
            if (!strcmp(expression_,"sad")) { h=78; y+=15; lid=12; }
            if (!strcmp(expression_,"sleepy") || !strcmp(expression_,"bored")) { h=34; y+=10; }
            if (!strcmp(expression_,"bored")) {h=right?52:44;x+=14;lid=8;}
            if (!strcmp(expression_,"thinking")) { x+=18; y-=20; h=82; }
            if (!strcmp(expression_,"embarrassed")) { x-=18; y+=24; h=60; }
            if (!strcmp(expression_,"disbelief")) { h=right?140:55; }
            if (!strcmp(expression_,"playful")) { h=right?55:100; x+=12; }
            if (!strcmp(expression_,"wink") && right) h=9;
            if (!strcmp(expression_,"dizzy")) {
                const uint32_t elapsed=now-started_,remaining=until_-now;
                float angle=elapsed*.0084f+i*3.14159265f;
                if(remaining>500){x=240+98*std::cos(angle)+5*std::sin(elapsed*.032f);y=236+58*std::sin(angle)+4*std::cos(elapsed*.024f);h=70;}
                else {x+=18*std::sin((500-remaining)*.055f)*remaining/500.f;h=90;}
            }
            h=108+(h-108)*intensity_;
            h=h*(1-closing)+8*closing;
            lv_obj_set_size(eye_[i],int(w),int(h));
            lv_obj_set_pos(eye_[i],int(x-w/2),int(y-h/2));
            lv_obj_set_size(lid_[i],int(w+4),lid);
            lv_obj_set_pos(lid_[i],int(x-w/2-2),int(y-h/2-1));
        }
    }
};
}
