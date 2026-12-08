#pragma once
#include "lvgl.h"
#include "motion_animation.hpp"
#include <cmath>
#include <stdint.h>
extern "C" const lv_font_t weather_polish_16;
namespace iskra {
struct WeatherKind {bool sun,cloud,rain,snow,storm,fog;};
constexpr WeatherKind weather_kind(int code){
    bool rain=(code>=51&&code<=67)||(code>=80&&code<=82)||code==95||code==96||code==99;
    bool snow=(code>=71&&code<=77)||code==85||code==86;
    bool fog=code==45||code==48;
    return {code==0||code==1,code==1||code==2||code==3||rain||snow||fog,rain,snow,code==95||code==96||code==99,fog};
}
inline const char *weather_condition_pl(int code,bool day){
    switch(code){
    case 0:return day?"słonecznie":"bezchmurnie";
    case 1:return "przeważnie pogodnie";
    case 2:return "częściowe zachmurzenie";
    case 3:return "pochmurno";
    case 45:case 48:return "mgła";
    case 51:case 53:case 55:return "mżawka";
    case 56:case 57:return "marznąca mżawka";
    case 61:return "lekki deszcz";
    case 63:return "umiarkowany deszcz";
    case 65:return "silny deszcz";
    case 66:case 67:return "marznący deszcz";
    case 71:case 73:case 75:case 77:case 85:case 86:return "opady śniegu";
    case 80:case 81:return "przelotny deszcz";
    case 82:return "silne opady deszczu";
    case 95:case 96:case 99:return "burza z deszczem";
    default:return "zmienna pogoda";
    }
}
class WeatherVisual {
    lv_obj_t *group_=nullptr,*glow_=nullptr,*sun_=nullptr,*moon_cut_=nullptr,*rays_[8]{};
    lv_obj_t *cloud_[4]{},*drops_[8]{},*wind_[3]{},*fog_[3]{},*bolt_=nullptr;
    lv_obj_t *place_=nullptr,*temperature_=nullptr,*condition_=nullptr;
    uint32_t started_=0,until_=0;WeatherKind kind_{};bool day_=true,windy_=false;
    static void visible(lv_obj_t *o,bool yes){if(!o)return;if(yes)lv_obj_remove_flag(o,LV_OBJ_FLAG_HIDDEN);else lv_obj_add_flag(o,LV_OBJ_FLAG_HIDDEN);}
    lv_obj_t *shape(int x,int y,int w,int h,uint32_t color,int radius,lv_opa_t opacity=LV_OPA_COVER){
        auto o=lv_obj_create(group_);if(!o)return nullptr;lv_obj_remove_style_all(o);lv_obj_remove_flag(o,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(o,LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,h);lv_obj_set_style_bg_color(o,lv_color_hex(color),0);
        lv_obj_set_style_bg_opa(o,opacity,0);lv_obj_set_style_radius(o,radius,0);return o;
    }
public:
    void clear(){if(group_)visible(group_,false);until_=0;}
    bool active()const{return until_!=0;}
    bool moving(uint32_t now)const {
        return active()&&(kind_.rain||kind_.snow||now-started_<160||int32_t(until_-now)<=160);
    }
    void demo_mixed(uint32_t now,uint32_t duration){set(1,true,25,"Animacja","--°C","nie pomiar pogody",now,duration);kind_.rain=true;draw(now);}
    void init(){
        group_=lv_obj_create(lv_screen_active());if(!group_)return;
        lv_obj_remove_style_all(group_);lv_obj_set_size(group_,480,480);
        lv_obj_remove_flag(group_,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(group_,LV_OBJ_FLAG_SCROLLABLE);lv_obj_set_scrollbar_mode(group_,LV_SCROLLBAR_MODE_OFF);
        glow_=shape(184,34,112,112,0xffca55,LV_RADIUS_CIRCLE,lv_opa_t(30));
        sun_=shape(216,65,48,48,0xffca55,LV_RADIUS_CIRCLE);
        moon_cut_=shape(239,54,48,48,0x000000,LV_RADIUS_CIRCLE);
        for(int i=0;i<8;++i){float a=i*3.14159265f/4;rays_[i]=shape(237+int(37*std::cos(a)),88+int(37*std::sin(a)),5,13,0xffdc79,3);if(rays_[i])lv_obj_set_style_transform_rotation(rays_[i],i*450-900,0);}
        cloud_[0]=shape(173,91,67,48,0x557988,LV_RADIUS_CIRCLE);
        cloud_[1]=shape(205,69,75,68,0x7294a0,LV_RADIUS_CIRCLE);
        cloud_[2]=shape(251,91,59,48,0x557988,LV_RADIUS_CIRCLE);
        cloud_[3]=shape(176,106,135,34,0x5d7c89,17);
        for(int i=0;i<8;++i)drops_[i]=shape(i<4?30+i*18:392+(i-4)*18,140,5,17,0x36d5eb,3);
        for(int i=0;i<3;++i){wind_[i]=shape(350-i*10,72+i*17,67+i*8,4,0x9fe5ef,2);fog_[i]=shape(195+i*5,146+i*11,90-i*10,4,0x9baebc,2);}
        bolt_=lv_line_create(group_);
        if(bolt_){static const lv_point_precise_t bolt_points[]={{362,63},{341,106},{362,106},{340,151}};
            lv_line_set_points(bolt_,bolt_points,4);lv_obj_set_style_line_color(bolt_,lv_color_hex(0xffd45c),0);lv_obj_set_style_line_width(bolt_,6,0);
            lv_obj_remove_flag(bolt_,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(bolt_,LV_OBJ_FLAG_SCROLLABLE);}
        auto make_label=[&](int y,const lv_font_t *font,uint32_t color){auto obj=lv_label_create(group_);if(!obj)return static_cast<lv_obj_t*>(nullptr);
            lv_obj_remove_flag(obj,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(obj,LV_OBJ_FLAG_SCROLLABLE);lv_obj_set_scrollbar_mode(obj,LV_SCROLLBAR_MODE_OFF);lv_obj_set_width(obj,400);lv_obj_set_pos(obj,40,y);
            lv_obj_set_style_text_align(obj,LV_TEXT_ALIGN_CENTER,0);lv_obj_set_style_text_color(obj,lv_color_hex(color),0);lv_obj_set_style_text_font(obj,font,0);return obj;};
        place_=make_label(344,&weather_polish_16,0xd5e7eb);
        temperature_=make_label(366,&lv_font_montserrat_20,0xf3fbfc);
        condition_=make_label(392,&weather_polish_16,0x88a8b1);
        visible(group_,false);
    }
    void set(int code,bool day,float wind,const char *place,const char *temperature,const char *condition,uint32_t now,uint32_t duration=10000){
        if(!group_){init();}
        if(!group_||!place_||!temperature_||!condition_)return;
        kind_=weather_kind(code);day_=day;windy_=wind>=20;started_=now;until_=now+duration;
        lv_label_set_text(place_,place?place:"Warszawa");lv_label_set_text(temperature_,temperature?temperature:"--°C");
        lv_label_set_text(condition_,condition?condition:"zmienna pogoda");visible(group_,true);draw(now);
    }
    void draw(uint32_t now){
        if(!group_||!until_)return;
        if(int32_t(now-until_)>=0){visible(group_,false);until_=0;return;}
        const float age=float(now-started_);
        const lv_opa_t opacity=lv_opa_t(float(LV_OPA_COVER)*fade_window(age,float(until_-now),160.f));
        if(lv_obj_get_style_opa(group_,LV_PART_MAIN)!=opacity)lv_obj_set_style_opa(group_,opacity,LV_PART_MAIN);
        const bool sunny=kind_.sun&&day_,night_clear=kind_.sun&&!day_;
        visible(glow_,sunny||kind_.cloud);
        if(glow_){lv_obj_set_style_bg_color(glow_,lv_color_hex(sunny?0xffca55:0x49cced),0);lv_obj_set_style_bg_opa(glow_,lv_opa_t(sunny?30:22),0);}
        visible(sun_,kind_.sun);if(sun_)lv_obj_set_style_bg_color(sun_,lv_color_hex(day_?0xffca55:0xe6f4fb),0);visible(moon_cut_,night_clear);
        for(auto r:rays_)visible(r,sunny);
        for(auto c:cloud_)visible(c,kind_.cloud);
        visible(bolt_,kind_.storm);
        for(int i=0;i<8;++i){
            visible(drops_[i],kind_.rain||kind_.snow);
            if(kind_.rain){
                const float phase=std::fmod(age/1700.f+i*(31.f/190.f),1.f);
                lv_obj_set_size(drops_[i],5,16);lv_obj_set_style_bg_color(drops_[i],lv_color_hex(0x36d5eb),0);
                lv_obj_set_style_radius(drops_[i],3,0);lv_obj_set_style_bg_opa(drops_[i],lv_opa_t(150+100*fade_window(phase,1.f-phase,.1f)),0);
                lv_obj_set_pos(drops_[i],i<4?30+i*18:392+(i-4)*18,137+int(28*phase));
            }else if(kind_.snow){
                const unsigned flake=i<3?0:i<6?1:2,arm=i%3;const float phase=std::fmod(age/5200.f+flake*.37f,1.f);
                const int cx=flake==0?52:flake==1?428:(i==6?124:356),cy=(flake==0?148:flake==1?144:160)+int(18*phase);
                lv_obj_set_style_bg_color(drops_[i],lv_color_hex(0xe8faff),0);
                if(flake<2){lv_obj_set_size(drops_[i],20,3);lv_obj_set_style_radius(drops_[i],2,0);lv_obj_set_style_transform_rotation(drops_[i],arm*600,0);lv_obj_set_pos(drops_[i],cx-10,cy-1);}
                else {lv_obj_set_size(drops_[i],7,7);lv_obj_set_style_radius(drops_[i],LV_RADIUS_CIRCLE,0);lv_obj_set_pos(drops_[i],cx,cy);}
                lv_obj_set_style_bg_opa(drops_[i],lv_opa_t(135+120*fade_window(phase,1.f-phase,.14f)),0);
            }
        }
        for(int i=0;i<3;++i){visible(wind_[i],windy_);visible(fog_[i],kind_.fog);}
    }
};
static_assert(weather_kind(0).sun&&!weather_kind(0).rain&&!weather_kind(0).snow,"Sun must never display rain or snow");
static_assert(weather_kind(63).rain&&!weather_kind(63).sun&&!weather_kind(63).snow,"Rain must not display sun or snow");
static_assert(weather_kind(73).snow&&!weather_kind(73).rain,"Snow is separate from rain");
}
