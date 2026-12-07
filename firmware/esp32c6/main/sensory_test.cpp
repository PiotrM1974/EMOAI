#include "sensory.hpp"
using namespace iskra;
constexpr bool pet_test(){
    Petting p;
    if(p.update(true,10,10,0)||p.update(true,10,10,400))return false;
    p.update(true,35,10,450);p.update(true,60,10,500);
    if(!p.update(true,85,10,550))return false;
    if(p.update(true,20,10,600))return false; // cooldown
    p.update(false,0,0,700);
    if(p.update(true,100,100,3000))return false; // new contact, not a jump
    return !p.update(true,101,100,3400); // touch jitter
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
static_assert(pet_test(),"Petting needs travel and time, ignores hold/jitter, and has cooldown");
static_assert(motion_test(),"Strong shake requires two peaks and survives ordinary shake cooldown");
