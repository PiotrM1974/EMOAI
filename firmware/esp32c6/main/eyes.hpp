#pragma once
#include "lvgl.h"
#include "esp_random.h"
#include <cmath>
#include <cstring>

namespace iskra {
class Eyes {
    lv_obj_t *eye_[2]{}, *lid_[2]{};
    char expression_[24] = "neutral";
    uint32_t until_ = 0, blink_at_ = 2000, blink_end_ = 0;
    float gaze_x_ = 0, gaze_y_ = 0, intensity_ = 1;
    static bool known(const char *s) {
        const char *names[] = {"neutral","curious","happy","surprised","annoyed","sad","sleepy","dizzy","fear","skeptical","thinking","amused","embarrassed","disbelief","playful","bored","wink"};
        for (auto n : names) if (!strcmp(n,s)) return true;
        return false;
    }
public:
    void init() {
        auto screen = lv_screen_active();
        lv_obj_set_style_bg_color(screen, lv_color_black(), 0);
        lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
        for (int i=0;i<2;++i) {
            eye_[i] = lv_obj_create(screen);
            lv_obj_remove_style_all(eye_[i]);
            lv_obj_set_style_bg_color(eye_[i],lv_color_hex(0x54eaff),0);
            lv_obj_set_style_bg_opa(eye_[i],LV_OPA_COVER,0);
            lv_obj_set_style_radius(eye_[i],24,0);
            lid_[i] = lv_obj_create(screen);
            lv_obj_remove_style_all(lid_[i]);
            lv_obj_set_style_bg_color(lid_[i],lv_color_black(),0);
            lv_obj_set_style_bg_opa(lid_[i],LV_OPA_COVER,0);
        }
    }
    bool set(const char *name, float intensity, float x, float y, uint32_t duration, uint32_t now) {
        if (!name || !known(name) || !std::isfinite(intensity) || !std::isfinite(x) || !std::isfinite(y) ||
            intensity<0 || intensity>1 || x < -1 || x>1 || y < -1 || y>1 || duration<500 || duration>8000) return false;
        strncpy(expression_,name,sizeof(expression_)-1);
        intensity_=intensity; gaze_x_=x*26; gaze_y_=y*20; until_=now+duration;
        return true;
    }
    void draw(uint32_t now) {
        if (until_ && int32_t(now-until_) >= 0) { strcpy(expression_,"neutral"); until_=0; gaze_x_=gaze_y_=0; }
        if (int32_t(now-blink_at_) >= 0) { blink_end_=now+130; blink_at_=now+2500+esp_random()%4000; }
        bool blink = int32_t(blink_end_-now)>0;
        for (int i=0;i<2;++i) {
            float w=86,h=108,x=142+i*196+gaze_x_,y=236+gaze_y_;
            int lid=0; bool right=i==1;
            if (!strcmp(expression_,"curious")) { h=right?125:100; y-=6; }
            if (!strcmp(expression_,"happy") || !strcmp(expression_,"amused")) { h=38; y-=10; }
            if (!strcmp(expression_,"surprised") || !strcmp(expression_,"fear")) { w=104; h=145; if (!strcmp(expression_,"fear")) x+=3*std::sin(now*.055f); }
            if (!strcmp(expression_,"annoyed") || !strcmp(expression_,"skeptical")) { h=right?65:90; lid=22; }
            if (!strcmp(expression_,"sad")) { h=78; y+=15; lid=12; }
            if (!strcmp(expression_,"sleepy") || !strcmp(expression_,"bored")) { h=34; y+=10; }
            if (!strcmp(expression_,"thinking")) { x+=18; y-=20; h=82; }
            if (!strcmp(expression_,"embarrassed")) { x-=18; y+=24; h=60; }
            if (!strcmp(expression_,"disbelief")) { h=right?140:55; }
            if (!strcmp(expression_,"playful")) { h=right?55:100; x+=12; }
            if (!strcmp(expression_,"wink") && right) h=9;
            if (!strcmp(expression_,"dizzy")) { float angle=now*.007f+i*3.14159265f; x=240+98*std::cos(angle); y=236+58*std::sin(angle); h=70; }
            h=108+(h-108)*intensity_;
            if (blink) h=8;
            lv_obj_set_size(eye_[i],int(w),int(h));
            lv_obj_set_pos(eye_[i],int(x-w/2),int(y-h/2));
            lv_obj_set_size(lid_[i],int(w+4),lid);
            lv_obj_set_pos(lid_[i],int(x-w/2-2),int(y-h/2-1));
        }
    }
};
}
