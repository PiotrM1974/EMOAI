#pragma once
#include "lvgl.h"
#include "eyes.hpp"
#include <atomic>
#include <cmath>
#include <cstdint>

namespace iskra {
// Small, static LVGL scene. The paper is allocated once and never requests AI,
// audio, or network activity.
class NewspaperVisual {
    lv_obj_t *group_=nullptr;
    std::atomic<bool> active_{false};
    uint32_t started_=0,transition_started_=0;
    float position_=0,transition_from_=0;
    bool ready_=false;

    static void visible(lv_obj_t *obj,bool show){
        if(!obj)return;
        if(show)lv_obj_remove_flag(obj,LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(obj,LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_t *shape(int x,int y,int w,int h,uint32_t color,int radius=1){
        if(!group_)return nullptr;
        auto obj=lv_obj_create(group_);
        if(!obj)return nullptr;
        lv_obj_remove_style_all(obj);lv_obj_remove_flag(obj,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(obj,LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_pos(obj,x,y);lv_obj_set_size(obj,w,h);
        lv_obj_set_style_bg_opa(obj,LV_OPA_COVER,0);
        lv_obj_set_style_bg_color(obj,lv_color_hex(color),0);
        lv_obj_set_style_radius(obj,radius,0);
        return obj;
    }
    bool add(int x,int y,int w,int h,uint32_t color,int radius=1){return shape(x,y,w,h,color,radius)!=nullptr;}
public:
    bool init(){
        group_=lv_obj_create(lv_screen_active());
        if(!group_)return false;
        lv_obj_remove_style_all(group_);lv_obj_set_size(group_,480,480);
        lv_obj_remove_flag(group_,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(group_,LV_OBJ_FLAG_SCROLLABLE);lv_obj_set_scrollbar_mode(group_,LV_SCROLLBAR_MODE_OFF);
        visible(group_,false);
        bool ok=true;
        ok=add(32,178,208,218,0xd5e3e5,3)&&ok;
        ok=add(240,178,208,218,0xc5d7da,3)&&ok;
        ok=add(238,178,4,218,0x8ba7ac,0)&&ok;
        ok=add(48,194,175,12,0x173943,1)&&ok;
        ok=add(256,194,176,12,0x173943,1)&&ok;
        ok=add(50,218,122,4,0x5d858d,1)&&ok;
        ok=add(50,227,144,4,0x5d858d,1)&&ok;
        ok=add(50,242,68,56,0x54eaff,1)&&ok;
        ok=add(129,242,88,4,0x5d858d,1)&&ok;
        ok=add(129,252,76,4,0x5d858d,1)&&ok;
        ok=add(129,262,85,4,0x5d858d,1)&&ok;
        ok=add(50,310,167,4,0x5d858d,1)&&ok;
        ok=add(50,320,155,4,0x5d858d,1)&&ok;
        ok=add(50,330,168,4,0x5d858d,1)&&ok;
        ok=add(257,218,168,4,0x5d858d,1)&&ok;
        ok=add(257,228,145,4,0x5d858d,1)&&ok;
        ok=add(257,247,168,4,0x5d858d,1)&&ok;
        ok=add(257,257,153,4,0x5d858d,1)&&ok;
        ok=add(257,267,166,4,0x5d858d,1)&&ok;
        ok=add(257,286,168,4,0x5d858d,1)&&ok;
        ok=add(257,296,151,4,0x5d858d,1)&&ok;
        ok=add(257,306,168,4,0x5d858d,1)&&ok;
        ready_=ok;
        return ready_;
    }
    bool active()const{return active_.load();}
    bool set_active(bool enabled,uint32_t now){
        if(!ready_)return false;
        const bool previous=active_.exchange(enabled);
        if(previous!=enabled){
            started_=transition_started_=now;
            transition_from_=position_;
            if(enabled){
                lv_obj_set_y(group_,int(320*(1.f-position_)));
                visible(group_,true);
            }
        }
        return true;
    }
    bool moving(uint32_t now)const{
        const bool reading=active();
        if(position_!=(reading?1.f:0.f))return true;
        if(!reading)return false;
        const uint32_t phase=(now-started_)%14000;
        return phase>=9600&&phase<12400;
    }
    void draw(uint32_t now,Eyes &eyes){
        if(!ready_)return;
        const bool reading=active();
        const float target=reading?1.f:0.f;
        if(position_!=target){
            position_=transition_from_+(target-transition_from_)*smoothstep(float(now-transition_started_)/420.f);
            lv_obj_set_y(group_,int(320*(1.f-position_)));
            if(position_==0.f&&!reading)visible(group_,false);
        }
        if(!reading){eyes.set_idle_peek(0,0);return;}
        const uint32_t phase=(now-started_)%14000;
        int16_t lift=0,gaze=0;
        if(phase>=9600&&phase<10200)lift=int16_t(118*smoothstep(float(phase-9600)/600.f));
        else if(phase>=10200&&phase<11800){
            lift=118;const float t=float(phase-10200)/1600.f;
            if(t<.25f)gaze=int16_t(-12*smoothstep(t*4));
            else if(t<.5f)gaze=int16_t(-12+24*smoothstep((t-.25f)*4));
            else if(t<.75f)gaze=int16_t(12-12*smoothstep((t-.5f)*4));
        }else if(phase>=11800&&phase<12400)lift=int16_t(118*(1-smoothstep(float(phase-11800)/600.f)));
        eyes.set_idle_peek(lift,gaze);
    }
};
}
