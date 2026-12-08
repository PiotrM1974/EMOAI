#pragma once
#include <cmath>
#include <stdint.h>

namespace iskra {
constexpr float smoothstep(float t) {
    if(t<=0.f) return 0.f;
    if(t>=1.f) return 1.f;
    return t*t*(3.f-2.f*t);
}

constexpr float follow_motion(float current,float target,uint32_t elapsed_ms,float time_constant_ms) {
    const float elapsed=elapsed_ms>40?40.f:float(elapsed_ms);
    const float next=current+(target-current)*elapsed/(time_constant_ms+elapsed);
    return std::fabs(target-next)<.35f?target:next;
}

constexpr float fade_window(float elapsed,float remaining,float fade_duration) {
    return smoothstep(elapsed/fade_duration)*smoothstep(remaining/fade_duration);
}

constexpr float tilt_gaze_x(float ax,float ay,float az) {
    if(!std::isfinite(ax)||!std::isfinite(ay)||!std::isfinite(az)) return 0.f;
    const float magnitude_squared=ax*ax+ay*ay+az*az;
    if(magnitude_squared<55.f||magnitude_squared>150.f) return 0.f;
    const float magnitude=std::fabs(ax);
    if(magnitude<=1.2f) return 0.f;
    const float displacement=magnitude>=8.f?52.f:(magnitude-1.2f)*(52.f/6.8f);
    return ax<0.f?-displacement:displacement;
}
}
