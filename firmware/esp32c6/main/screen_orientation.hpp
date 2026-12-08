#pragma once
#include <cmath>
#include <stddef.h>
#include <stdint.h>

namespace iskra {
enum class ScreenRotation { Upright, Left90, Inverted, Right90, Unknown };

class ScreenOrientation {
    ScreenRotation rotation_=ScreenRotation::Upright, candidate_=ScreenRotation::Unknown;
    uint32_t candidate_since_=0,last_sample_=0;

    static constexpr ScreenRotation from_gravity(float x,float y,float z) {
        if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z))return ScreenRotation::Unknown;
        const float total=x*x+y*y+z*z;
        if(total<72.f||total>125.f||x*x+y*y<45.f)return ScreenRotation::Unknown;
        const float horizontal=std::fabs(x),vertical=std::fabs(y);
        // The side placement was verified with the key edge facing up.
        // Use the quarter turns as seen from the display side of the board.
        if(horizontal>vertical+2.5f)return x>0.f?ScreenRotation::Left90:ScreenRotation::Right90;
        if(vertical>horizontal+2.5f)return y<0.f?ScreenRotation::Inverted:ScreenRotation::Upright;
        return ScreenRotation::Unknown;
    }

public:
    constexpr ScreenRotation rotation() const {return rotation_;}
    constexpr ScreenRotation update(float x,float y,float z,uint32_t now) {
        const auto next=from_gravity(x,y,z);
        if(next==rotation_||next==ScreenRotation::Unknown)candidate_=ScreenRotation::Unknown;
        else if(next!=candidate_||now-last_sample_>120){
            candidate_=next;
            candidate_since_=now;
        }else if(now-candidate_since_>=480){
            rotation_=next;
            candidate_=ScreenRotation::Unknown;
        }
        last_sample_=now;
        return rotation_;
    }
};

// The LVGL adapter sends each partial buffer directly to the panel. Rotate
// the packed RGB565 pixels in place, using one scratch bit per pixel.
constexpr void rotate_rgb565(uint16_t *pixels,size_t width,size_t height,ScreenRotation rotation,uint8_t *visited) {
    const size_t count=width*height;
    if(rotation==ScreenRotation::Inverted) {
        for(size_t i=0;i<count/2;++i){
            const uint16_t left=pixels[i];
            pixels[i]=pixels[count-1-i];
            pixels[count-1-i]=left;
        }
        return;
    }
    if(rotation!=ScreenRotation::Left90&&rotation!=ScreenRotation::Right90)return;
    for(size_t i=0;i<(count+7)/8;++i)visited[i]=0;
    for(size_t start=0;start<count;++start) {
        if(visited[start/8]&(1u<<(start%8)))continue;
        size_t source=start;
        uint16_t held=pixels[source];
        do {
            visited[source/8]|=uint8_t(1u<<(source%8));
            const size_t row=source/width,column=source%width;
            const size_t dest=rotation==ScreenRotation::Left90?(width-1-column)*height+row:
                                                               column*height+(height-1-row);
            const uint16_t displaced=pixels[dest];
            pixels[dest]=held;
            held=displaced;
            source=dest;
        }while(source!=start);
    }
}

bool init_screen_rotation();
bool set_screen_rotation(ScreenRotation rotation);
}
