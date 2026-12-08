#include "sensory.hpp"
#include "motion_animation.hpp"
#include "screen_orientation.hpp"
using namespace iskra;
constexpr TouchAction stroke(Petting &touch,uint32_t start){
    touch.update(true,10,10,start);
    touch.update(true,35,10,start+100);
    touch.update(true,60,10,start+200);
    return touch.update(true,85,10,start+300);
}
constexpr bool three_strokes_test(){
    Petting touch;
    if(stroke(touch,0)!=TouchAction::Pet || touch.update(false,0,0,350)!=TouchAction::None) return false;
    if(stroke(touch,500)!=TouchAction::Pet || touch.update(false,0,0,850)!=TouchAction::None) return false;
    if(stroke(touch,1000)!=TouchAction::Flower || touch.update(false,0,0,1350)!=TouchAction::None) return false;
    return stroke(touch,1500)==TouchAction::Pet;
}
constexpr bool tap_test(){
    Petting touch;
    if(stroke(touch,0)!=TouchAction::Pet || touch.update(false,0,0,350)!=TouchAction::None) return false;
    touch.update(true,120,120,500);
    touch.update(true,122,121,540);
    if(touch.update(false,0,0,590)!=TouchAction::Tap) return false;
    if(stroke(touch,1000)!=TouchAction::Pet || touch.update(false,0,0,1350)!=TouchAction::None) return false;
    return stroke(touch,1500)==TouchAction::Flower;
}
constexpr bool sustained_touch_test(){
    Petting touch;
    if(stroke(touch,0)!=TouchAction::Pet) return false;
    if(touch.update(true,145,10,2150)!=TouchAction::None) return false;
    if(touch.update(true,200,10,2350)!=TouchAction::None) return false;
    if(touch.update(false,0,0,2400)!=TouchAction::None) return false;
    touch.update(true,100,100,3000);
    touch.update(true,101,100,3400);
    if(touch.update(false,0,0,3500)!=TouchAction::None) return false;
    touch.update(true,20,20,4000);
    touch.update(true,55,20,4080);
    return touch.update(false,0,0,4100)==TouchAction::None;
}
constexpr bool stroke_timeout_test(){
    Petting touch;
    if(stroke(touch,0)!=TouchAction::Pet) return false;
    touch.update(false,0,0,350);
    if(stroke(touch,500)!=TouchAction::Pet) return false;
    touch.update(false,0,0,850);
    return stroke(touch,8500)==TouchAction::Pet;
}
constexpr bool motion_test(){
    MotionDetector m;
    if(m.update(0,0,9.81f,0)!=Gesture::None)return false;
    if(m.update(0,0,9.81f,2000)!=Gesture::None)return false;
    m.update(0,0,28,2100);
    m.update(0,0,9.81f,2150);
    if(m.update(0,0,28,2300)!=Gesture::StrongShake)return false;
    m.update(0,0,9.81f,2400);
    if(m.update(0,0,28,2500)==Gesture::StrongShake)return false;
    return true;
}
static_assert(three_strokes_test(),"Only the third separate stroke yields a flower and restarts the count");
static_assert(tap_test(),"A short tap yields Tap and does not advance the stroke count");
static_assert(sustained_touch_test(),"A stroke counts once per contact and neither a hold nor a short drag is a tap");
static_assert(stroke_timeout_test(),"Old strokes do not carry into a later series");
static_assert(motion_test(),"Strong shake requires two peaks and survives ordinary shake cooldown");

static_assert(tilt_gaze_x(0.7f,0.0f,9.78f)==0.f,"Level-device noise must not move the eyes");
static_assert(tilt_gaze_x(-8.f,0.f,5.67f)==-52.f,"A left tilt must produce a clear displacement");
static_assert(tilt_gaze_x(8.f,0.f,5.67f)==52.f,"A right tilt must produce a clear displacement");
static_assert(tilt_gaze_x(4.f,0.f,8.96f)>15.f&&tilt_gaze_x(4.f,0.f,8.96f)<40.f,
              "Intermediate tilt must use a proportional displacement");
static_assert(tilt_gaze_x(25.f,0.f,5.f)==0.f,"A strong acceleration must not be interpreted as gravity tilt");
constexpr bool motion_animation_test(){
    const float first=follow_motion(0.f,52.f,20,85.f);
    if(first<=0.f||first>=13.f) return false;
    float position=first;
    for(unsigned frame=0;frame<24;++frame) position=follow_motion(position,52.f,20,85.f);
    if(position<51.5f||position>52.f) return false;
    const float returning=follow_motion(position,0.f,20,85.f);
    if(returning<=38.f||returning>=position) return false;
    for(unsigned frame=0;frame<25;++frame) position=follow_motion(position,0.f,20,85.f);
    return position==0.f && smoothstep(0.f)==0.f && smoothstep(.5f)==.5f && smoothstep(1.f)==1.f;
}
static_assert(motion_animation_test(),"Motion must approach both target and neutral over multiple frames without overshoot");
static_assert(fade_window(0.f,150.f,30.f)==0.f&&fade_window(75.f,75.f,30.f)==1.f
              &&fade_window(150.f,0.f,30.f)==0.f,"Animated particles must be hidden at loop boundaries");

constexpr bool screen_orientation_test(){
    ScreenOrientation sensor;
    for(uint32_t t=0;t<480;t+=40)
        if(sensor.update(9.8f,0,0,t)!=ScreenRotation::Upright)return false;
    if(sensor.update(9.8f,0,0,480)!=ScreenRotation::Left90)return false;
    if(sensor.update(0,0,9.8f,520)!=ScreenRotation::Left90)return false;
    if(sensor.update(20,0,0,560)!=ScreenRotation::Left90)return false;
    for(uint32_t t=600;t<=1080;t+=40)sensor.update(0,-9.8f,0,t);
    if(sensor.rotation()!=ScreenRotation::Inverted)return false;
    for(uint32_t t=1120;t<=1600;t+=40)sensor.update(-9.8f,0,0,t);
    if(sensor.rotation()!=ScreenRotation::Right90)return false;
    for(uint32_t t=1640;t<=2120;t+=40)sensor.update(0,9.8f,0,t);
    return sensor.rotation()==ScreenRotation::Upright;
}
static_assert(screen_orientation_test(),"Physical side placement must select the matching LVGL quarter turn");
constexpr bool orientation_gap_test(){
    ScreenOrientation sensor;
    sensor.update(-9.8f,0,0,0);
    if(sensor.update(-9.8f,0,0,700)!=ScreenRotation::Upright)return false;
    for(uint32_t t=740;t<1180;t+=40)
        if(sensor.update(-6.9f,6.9f,0,t)!=ScreenRotation::Upright)return false;
    return sensor.update(-9.8f,0,0,1180)==ScreenRotation::Upright;
}
static_assert(orientation_gap_test(),"Stale or diagonal samples cannot accumulate a bogus rotation");
constexpr bool rotated_pixels(ScreenRotation rotation,const uint16_t (&expected)[6]){
    uint16_t pixels[]{1,2,3,4,5,6};
    uint8_t visited[1]{};
    rotate_rgb565(pixels,3,2,rotation,visited);
    for(unsigned i=0;i<6;++i)if(pixels[i]!=expected[i])return false;
    return true;
}
static_assert(rotated_pixels(ScreenRotation::Left90,{3,6,2,5,1,4}),"Rectangular pixels must rotate counterclockwise");
static_assert(rotated_pixels(ScreenRotation::Right90,{4,1,5,2,6,3}),"Rectangular pixels must rotate clockwise");
static_assert(rotated_pixels(ScreenRotation::Inverted,{6,5,4,3,2,1}),"Upside-down pixels must reverse both axes");
constexpr bool rotation_round_trip(){
    uint16_t pixels[77]{};
    uint8_t visited[10]{};
    for(unsigned i=0;i<77;++i)pixels[i]=uint16_t(i+1);
    rotate_rgb565(pixels,11,7,ScreenRotation::Left90,visited);
    rotate_rgb565(pixels,7,11,ScreenRotation::Right90,visited);
    for(unsigned i=0;i<77;++i)if(pixels[i]!=i+1)return false;
    return true;
}
static_assert(rotation_round_trip(),"Opposite turns of a rectangular buffer must preserve all pixels across scratch bytes");
