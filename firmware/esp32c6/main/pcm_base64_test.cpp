#include "pcm_base64.hpp"
constexpr bool decoder_test(){
    iskra::PcmBase64 d;int16_t out[2]{};unsigned n=0,total=0;int16_t expected[3]={1,-1,0};
    for(char c:"AQD//wAA") {if(!c)break;if(!d.next(c,out,n))return false;for(unsigned i=0;i<n;++i)if(out[i]!=expected[total++])return false;}
    if(total!=3||!d.complete())return false;
    iskra::PcmBase64 padded;
    for(char c:"AQD//w=="){if(!c)break;if(!padded.next(c,out,n))return false;}
    if(!padded.complete()||padded.next('A',out,n))return false;
    iskra::PcmBase64 odd;
    for(char c:"AQ=="){if(!c)break;if(!odd.next(c,out,n))return false;}
    return !odd.complete();
}
static_assert(decoder_test(),"PCM decoder must preserve samples across arbitrary byte boundaries and padding");
constexpr bool long_audio(){
    iskra::PcmBase64 d;int16_t out[2]{};unsigned n=0,total=0;
    for(unsigned i=0;i<40000;++i){if(!d.next('A',out,n))return false;total+=n;}
    return d.complete()&&total==15000;
}
static_assert(long_audio(),"Audio over the old 32KB JSON bound must stream without allocation");
