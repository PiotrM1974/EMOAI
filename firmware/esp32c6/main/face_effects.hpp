#pragma once
#include "lvgl.h"
#include "motion_animation.hpp"
#include <cmath>
#include <cstring>
#include <initializer_list>
namespace iskra {
// Reusable primitives: no images, allocations or object deletion per frame.
class FaceEffects {
    lv_obj_t *group_=nullptr,*parts_[40]{},*text_[3]{};
    unsigned used_=0; uint32_t start_=0,until_=0; char name_[24]="none";
    struct Style {uint32_t color=0;int radius=-1,angle=-1;lv_opa_t opacity=LV_OPA_COVER;};Style styles_[40]{};
    static void visible(lv_obj_t *o,bool v){if(v==!lv_obj_has_flag(o,LV_OBJ_FLAG_HIDDEN))return;if(v)lv_obj_remove_flag(o,LV_OBJ_FLAG_HIDDEN);else lv_obj_add_flag(o,LV_OBJ_FLAG_HIDDEN);}
    void box(float x,float y,int w,int h,uint32_t color,int radius=0,int angle=0,lv_opa_t opacity=LV_OPA_COVER){
        if(used_>=40)return;
        auto &cache=styles_[used_];auto o=parts_[used_++];visible(o,true);
        lv_obj_set_pos(o,int(x),int(y));lv_obj_set_size(o,w,h);
        if(cache.color!=color){cache.color=color;lv_obj_set_style_bg_color(o,lv_color_hex(color),0);}
        if(cache.radius!=radius){cache.radius=radius;lv_obj_set_style_radius(o,radius,0);}
        if(cache.angle!=angle){cache.angle=angle;lv_obj_set_style_transform_rotation(o,angle,0);}
        if(cache.opacity!=opacity){cache.opacity=opacity;lv_obj_set_style_bg_opa(o,opacity,0);}
    }
    void line(float x,float y,float length,float angle,uint32_t color,int width=4,lv_opa_t opacity=LV_OPA_COVER){box(x,y,int(length),width,color,2,int(angle*572.9578f),opacity);}
public:
    static bool known(const char *n){if(!n)return false;for(auto s:{"none","flower","laugh","music","news","sleep","wake","celebrate","stars","professor","mail"})if(!strcmp(n,s))return true;return false;}
    const char *name()const{return name_;}
    bool active()const{return until_!=0;}
    void bring_to_front(){if(group_&&until_)lv_obj_move_foreground(group_);}
    void init(){
        group_=lv_obj_create(lv_screen_active());lv_obj_remove_style_all(group_);lv_obj_set_size(group_,480,480);
        lv_obj_remove_flag(group_,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(group_,LV_OBJ_FLAG_SCROLLABLE);lv_obj_set_scrollbar_mode(group_,LV_SCROLLBAR_MODE_OFF);
        for(auto &o:parts_){o=lv_obj_create(group_);lv_obj_remove_style_all(o);lv_obj_remove_flag(o,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(o,LV_OBJ_FLAG_SCROLLABLE);lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);visible(o,false);}
        for(auto &o:text_){o=lv_label_create(group_);lv_obj_remove_flag(o,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(o,LV_OBJ_FLAG_SCROLLABLE);lv_obj_set_scrollbar_mode(o,LV_SCROLLBAR_MODE_OFF);lv_obj_set_style_text_color(o,lv_color_hex(0xffda60),0);visible(o,false);}
        visible(group_,false);
    }
    bool set(const char *n,uint32_t duration,uint32_t now){
        if(!known(n)||duration<500||duration>8000)return false;
        if(!group_)init();
        strncpy(name_,n,sizeof name_-1);start_=now;until_=strcmp(n,"none")?now+duration:0;
        for(int i=0;i<3;++i){
            lv_label_set_text_static(text_[i],!strcmp(n,"laugh")?"HI":i==0?"Z":"z");
            lv_obj_set_style_text_font(text_[i],&lv_font_montserrat_20,0);
            lv_obj_set_style_text_opa(text_[i],LV_OPA_COVER,0);
            int scale=!strcmp(n,"laugh")?512-i*128:256;
            lv_obj_set_style_transform_scale_x(text_[i],scale,0);lv_obj_set_style_transform_scale_y(text_[i],scale,0);
            visible(text_[i],!strcmp(n,"laugh")||!strcmp(n,"sleep"));
        }
        visible(group_,until_!=0);if(until_)draw(now);return true;
    }
    void draw(uint32_t now){
        if(!until_)return;
        if(int32_t(now-until_)>=0){until_=0;strcpy(name_,"none");visible(group_,false);return;}
        const float age=float(uint32_t(now-start_));
        const float t=age/1000.f;
        const lv_opa_t opacity=lv_opa_t(float(LV_OPA_COVER)*fade_window(age,float(until_-now),160.f));
        if(lv_obj_get_style_opa(group_,LV_PART_MAIN)!=opacity)lv_obj_set_style_opa(group_,opacity,LV_PART_MAIN);
        used_=0;
        auto is=[&](const char *n){return !strcmp(name_,n);};
        if(is("flower")){
            float x=240+9*std::sin(t*3),y=100+5*std::sin(t*4);
            box(x-3,y+10,6,58,0x55cc78,3);box(x+1,y+36,23,10,0x55cc78,5,-250);
            for(int i=0;i<6;++i){float a=i*1.0472f+t*.5f;box(x+21*std::cos(a)-13,y+21*std::sin(a)-13,26,26,0xff85c4,13);}
            box(x-12,y-12,24,24,0xffdc55,12);
        }else if(is("laugh")){
            for(int i=0;i<3;++i)lv_obj_set_pos(text_[i],155+i*65,76+i*10+int(12*std::sin(t*4+i*1.7f)));
        }else if(is("professor")){
            box(195,85,90,25,0x7244bd,7);box(188,60,106,28,0x9e74e2,2,100);
            box(290,78,4,50,0xffcc50,2);box(283,118,17,18,0xffcc50,3);
        }else if(is("mail")||is("news")){
            box(187,66,106,76,0xdbeaf0,7);box(193,72,94,64,0x16394a,3);
            if(is("mail")){line(193,73,55,.59f,0xdbeaf0);line(240,103,55,-.59f,0xdbeaf0);}
            else {box(202,82,28,28,0x54eaff,2);for(int i=0;i<4;++i)box(i<2?239:202,83+i*12,i<2?39:76,4,0xdbeaf0,1);}
        }else if(is("sleep")){
            for(int i=0;i<3;++i){
                const float phase=std::fmod(t*.65f+i*.22f,1.f);
                lv_obj_set_pos(text_[i],285+i*29,100-i*22-int(18*smoothstep(phase)));
                lv_obj_set_style_text_opa(text_[i],lv_opa_t(float(LV_OPA_COVER)*fade_window(phase,1.f-phase,.2f)),0);
            }
        }else if(is("music")){
            for(int i=0;i<3;++i){float x=160+i*65,y=85+12*std::sin(t*3+i);box(x,y,5,39,0x79cfff,2);box(x-13,y+30,17,13,0x79cfff,7);box(x,y,20,5,0x79cfff,2);}
        }else if(is("celebrate")){
            for(int j=0;j<3;++j){
                const float phase=std::fmod(t*.9f+j*.33f,1.f),r=8+smoothstep(phase)*43;
                const uint32_t c=j==0?0xffcc55:j==1?0xff80b5:0x68dfff;
                const lv_opa_t opacity=lv_opa_t(float(LV_OPA_COVER)*fade_window(phase,1.f-phase,.22f));
                for(int i=0;i<10;++i){float a=i*.628319f;line(130+j*110+r*std::cos(a),92+r*std::sin(a),10,a,c,3,opacity);}
            }
        }else if(is("stars")){
            for(int j=0;j<5;++j){float a=t*3+j*1.256637f,x=240+115*std::cos(a),y=96+25*std::sin(a);line(x-8,y,16,0,0xffdb55);line(x,y-8,16,1.5708f,0xffdb55);}
        }else if(is("wake")){
            for(int i=0;i<7;++i){float a=3.45f+i*.42f;line(240+60*std::cos(a),155+60*std::sin(a),15+6*std::sin(t*6),a,0xffda55);}
        }
        for(unsigned i=used_;i<40;++i)visible(parts_[i],false);
    }
};
}
