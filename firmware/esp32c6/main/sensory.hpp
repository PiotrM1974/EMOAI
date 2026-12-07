#pragma once
#include <cmath>
#include <stdint.h>
namespace iskra {
struct Petting {
    bool down=false;int x=0,y=0,distance=0;uint32_t started=0,last=0;
    constexpr bool update(bool pressed,int px,int py,uint32_t now){
        if(!pressed){down=false;distance=0;return false;}
        if(!down){down=true;x=px;y=py;started=now;distance=0;return false;}
        int dx=px-x,dy=py-y;x=px;y=py;int step=(dx<0?-dx:dx)+(dy<0?-dy:dy);
        if(step>=3&&step<100)distance+=step;
        if(now-started>=300&&distance>=65&&(!last||now-last>=1800)){distance=0;last=now;return true;}
        return false;
    }
};
enum class Gesture {None,TiltLeft,TiltRight,Shake,StrongShake,Moving,Settled};
inline const char *gesture_name(Gesture g){switch(g){case Gesture::TiltLeft:return "tilt-left";case Gesture::TiltRight:return "tilt-right";case Gesture::Shake:return "shake";case Gesture::StrongShake:return "strong-shake";case Gesture::Moving:return "possible-picked-up";case Gesture::Settled:return "possible-set-down";default:return "none";}}
struct MotionDetector {
    bool initialized=false,moving=false;float x=0,y=0,z=0;uint32_t last_move=0,last_event=0,last_peak=0,last_strong=0;unsigned peaks=0;int tilt=0;
    constexpr Gesture update(float ax,float ay,float az,uint32_t now){
        if(!std::isfinite(ax)||!std::isfinite(ay)||!std::isfinite(az))return Gesture::None;
        if(!initialized){initialized=true;x=ax;y=ay;z=az;return Gesture::None;}
        float delta=std::fabs(ax-x)+std::fabs(ay-y)+std::fabs(az-z),a=ax*ax+ay*ay+az*az;x=ax;y=ay;z=az;
        if(a>625&&now-last_peak>100){peaks=now-last_peak<900?peaks+1:1;last_peak=now;}
        if(peaks>=2&&(!last_strong||now-last_strong>8000)){peaks=0;last_event=last_strong=now;return Gesture::StrongShake;}
        if(delta>2.5f)last_move=now;
        if(now-last_event<1200)return Gesture::None;
        if(a>280){last_event=now;return Gesture::Shake;}
        int current=ax>5?1:ax<-5?-1:0;
        if(current!=tilt){tilt=current;if(current){last_event=now;return current<0?Gesture::TiltLeft:Gesture::TiltRight;}}
        if(!moving&&delta>4){moving=true;last_event=now;return Gesture::Moving;}
        if(moving&&now-last_move>700){moving=false;last_event=now;return Gesture::Settled;}
        return Gesture::None;
    }
};
}
