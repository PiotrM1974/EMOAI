#pragma once
#include <cmath>
#include <stdint.h>
namespace iskra {
enum class TouchAction { None, Tap, Pet, Flower };
struct Petting {
    bool down=false,stroke_reported=false,jumped=false;
    int x=0,y=0,distance=0;
    uint32_t started=0,first_stroke=0;
    unsigned strokes=0;

    constexpr void cancel(){down=false;}

    constexpr TouchAction update(bool pressed,int px,int py,uint32_t now){
        if(!pressed){
            const bool tap=down&&!stroke_reported&&!jumped&&now-started<300&&distance<18;
            down=false;
            return tap?TouchAction::Tap:TouchAction::None;
        }
        if(!down){
            down=true;stroke_reported=false;jumped=false;
            x=px;y=py;started=now;distance=0;
            return TouchAction::None;
        }
        if(stroke_reported) return TouchAction::None;

        const int dx=px-x,dy=py-y;
        x=px;y=py;
        const int step=(dx<0?-dx:dx)+(dy<0?-dy:dy);
        if(step>=100) jumped=true;
        else if(step>=3) distance+=step;
        if(now-started<300||distance<65) return TouchAction::None;

        stroke_reported=true;
        if(!strokes||now-first_stroke>8000){
            first_stroke=now;
            strokes=0;
        }
        if(++strokes<3) return TouchAction::Pet;
        strokes=0;
        return TouchAction::Flower;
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
