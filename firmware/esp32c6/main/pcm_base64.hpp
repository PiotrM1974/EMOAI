#pragma once
#include <stdint.h>
namespace iskra {
// Incremental base64 -> complete little-endian PCM16 samples. No allocation.
struct PcmBase64 {
    uint8_t q[4]{};unsigned count=0;
    bool ended=false,half=false;uint8_t low=0;
    constexpr bool next(char c,int16_t out[2],unsigned &samples){
        samples=0;if(ended)return false;
        int v=c>='A'&&c<='Z'?c-'A':c>='a'&&c<='z'?c-'a'+26:c>='0'&&c<='9'?c-'0'+52:c=='+'?62:c=='/'?63:c=='='?64:-1;
        if(v<0)return false;
        q[count++]=uint8_t(v);if(count<4)return true;count=0;
        if(q[0]>=64||q[1]>=64||(q[2]==64&&q[3]!=64))return false;
        unsigned bytes=q[2]==64?1:q[3]==64?2:3;
        if((bytes==1&&(q[1]&15))||(bytes==2&&(q[2]&3)))return false;
        uint32_t a=q[0],b=q[1],c2=q[2],d=q[3];
        uint8_t decoded[3]={uint8_t(a*4u+b/16u),uint8_t((b%16u)*16u+c2/4u),uint8_t((c2%4u)*64u+d)};
        for(unsigned i=0;i<bytes;++i){
            if(half){out[samples++]=int16_t(uint32_t(low)+uint32_t(decoded[i])*256u);half=false;}
            else {low=decoded[i];half=true;}
        }
        ended=bytes<3;return true;
    }
    constexpr bool complete()const{return count==0&&!half;}
};
}
