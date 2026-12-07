#pragma once
#include "lvgl.h"
#include <cmath>
#include <stdint.h>
namespace iskra {
struct WeatherKind {bool sun,cloud,rain,snow,storm,fog;};
constexpr WeatherKind weather_kind(int code){
    bool rain=(code>=51&&code<=67)||(code>=80&&code<=82)||code==95||code==96||code==99;
    bool snow=(code>=71&&code<=77)||code==85||code==86;
    bool fog=code==45||code==48;
    return {code==0||code==1,code==1||code==2||code==3||rain||snow||fog,rain,snow,code==95||code==96||code==99,fog};
}
class WeatherVisual {
    lv_obj_t *group_=nullptr,*sun_=nullptr,*moon_cut_=nullptr,*rays_[8]{},*cloud_[4]{},*drops_[8]{},*wind_[3]{},*fog_[3]{},*bolt_=nullptr,*label_=nullptr;
    uint32_t until_=0;WeatherKind kind_{};bool day_=true,windy_=false;
    static void visible(lv_obj_t *o,bool yes){if(yes)lv_obj_remove_flag(o,LV_OBJ_FLAG_HIDDEN);else lv_obj_add_flag(o,LV_OBJ_FLAG_HIDDEN);}
    lv_obj_t *shape(int x,int y,int w,int h,uint32_t color,int radius){
        auto o=lv_obj_create(group_);lv_obj_remove_style_all(o);lv_obj_remove_flag(o,LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,h);lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);
        lv_obj_set_style_bg_color(o,lv_color_hex(color),0);lv_obj_set_style_radius(o,radius,0);return o;
    }
public:
    void clear(){if(group_)visible(group_,false);until_=0;}
    bool active()const{return until_!=0;}
    void demo_mixed(uint32_t now,uint32_t duration){set(1,true,25,"Animacja / nie pomiar pogody",now,duration);kind_.rain=true;draw(now);}
    void init(){
        group_=lv_obj_create(lv_screen_active());lv_obj_remove_style_all(group_);lv_obj_set_size(group_,480,480);
        lv_obj_remove_flag(group_,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(group_,LV_OBJ_FLAG_SCROLLABLE);
        sun_=shape(212,57,56,56,0xffcf4d,LV_RADIUS_CIRCLE);
        for(int i=0;i<8;++i){float a=i*3.14159265f/4;rays_[i]=shape(237+int(42*std::cos(a)),82+int(42*std::sin(a)),6,14,0xffcf4d,3);lv_obj_set_style_transform_rotation(rays_[i],i*450-900,0);}
        moon_cut_=shape(228,48,50,50,0x000000,LV_RADIUS_CIRCLE);
        cloud_[0]=shape(190,83,42,38,0xc0d5e0,LV_RADIUS_CIRCLE);cloud_[1]=shape(217,69,55,53,0xc0d5e0,LV_RADIUS_CIRCLE);
        cloud_[2]=shape(253,86,39,34,0xc0d5e0,LV_RADIUS_CIRCLE);cloud_[3]=shape(194,100,94,29,0xc0d5e0,14);
        for(int i=0;i<8;++i)drops_[i]=shape(i<4?30+i*18:392+(i-4)*18,140,5,17,0x56bfff,3);
        for(int i=0;i<3;++i){wind_[i]=shape(325-i*10,74+i*17,63+i*8,5,0x9fe5ef,3);fog_[i]=shape(195+i*5,137+i*10,90-i*10,4,0x9baebc,2);}
        bolt_=lv_line_create(group_);static const lv_point_precise_t bolt_points[]={{252,118},{238,140},{253,140},{235,162}};
        lv_line_set_points(bolt_,bolt_points,4);lv_obj_set_style_line_color(bolt_,lv_color_hex(0xffda49),0);lv_obj_set_style_line_width(bolt_,5,0);
        lv_obj_remove_flag(bolt_,LV_OBJ_FLAG_CLICKABLE);
        label_=lv_label_create(group_);lv_obj_set_width(label_,400);lv_obj_set_pos(label_,40,360);
        lv_obj_set_style_text_align(label_,LV_TEXT_ALIGN_CENTER,0);lv_obj_set_style_text_color(label_,lv_color_hex(0xc9e7ef),0);lv_obj_set_style_text_font(label_,&lv_font_montserrat_20,0);
        visible(group_,false);
    }
    void set(int code,bool day,float wind,const char *label,uint32_t now,uint32_t duration=60000){
        if(!group_){init();}
        kind_=weather_kind(code);day_=day;windy_=wind>=20;until_=now+duration;
        lv_label_set_text(label_,label);visible(group_,true);draw(now);
    }
    void draw(uint32_t now){
        if(!group_||!until_)return;
        if(int32_t(now-until_)>=0){visible(group_,false);until_=0;return;}
        visible(sun_,kind_.sun);visible(moon_cut_,kind_.sun&&!day_);
        for(auto r:rays_)visible(r,kind_.sun&&day_);
        for(auto c:cloud_)visible(c,kind_.cloud);
        visible(bolt_,kind_.storm);
        for(int i=0;i<8;++i){visible(drops_[i],kind_.rain||kind_.snow);lv_obj_set_size(drops_[i],kind_.snow?7:5,kind_.snow?7:17);lv_obj_set_style_bg_color(drops_[i],lv_color_hex(kind_.snow?0xf0faff:0x56bfff),0);lv_obj_set_y(drops_[i],140+(now/(kind_.snow?30:9)+i*31)%190);}
        for(int i=0;i<3;++i){visible(wind_[i],windy_);visible(fog_[i],kind_.fog);}
    }
};
static_assert(weather_kind(0).sun&&!weather_kind(0).rain&&!weather_kind(0).snow,"Sun must never display rain or snow");
static_assert(weather_kind(63).rain&&!weather_kind(63).sun&&!weather_kind(63).snow,"Rain must not display sun or snow");
static_assert(weather_kind(73).snow&&!weather_kind(73).rain,"Snow is separate from rain");
}
