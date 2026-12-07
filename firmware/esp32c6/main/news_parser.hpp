#pragma once
#include <cstddef>
#include <cstdint>
namespace iskra {
constexpr bool news_equal(const char*a,const char*b){while(*a&&*a==*b){++a;++b;}return *a==*b;}
constexpr bool news_prefix(const char*a,const char*b){while(*b)if(*a++!=*b++)return false;return true;}
constexpr unsigned latin2(unsigned c){
    constexpr unsigned map[]={0xa0,0x104,0x2d8,0x141,0xa4,0x13d,0x15a,0xa7,0xa8,0x160,0x15e,0x164,0x179,0xad,0x17d,0x17b,0xb0,0x105,0x2db,0x142,0xb4,0x13e,0x15b,0x2c7,0xb8,0x161,0x15f,0x165,0x17a,0x2dd,0x17e,0x17c,0x154,0xc1,0xc2,0x102,0xc4,0x139,0x106,0xc7,0x10c,0xc9,0x118,0xcb,0x11a,0xcd,0xce,0x10e,0x110,0x143,0x147,0xd3,0xd4,0x150,0xd6,0xd7,0x158,0x16e,0xda,0x170,0xdc,0xdd,0x162,0xdf,0x155,0xe1,0xe2,0x103,0xe4,0x13a,0x107,0xe7,0x10d,0xe9,0x119,0xeb,0x11b,0xed,0xee,0x10f,0x111,0x144,0x148,0xf3,0xf4,0x151,0xf6,0xf7,0x159,0x16f,0xfa,0x171,0xfc,0xfd,0x163,0x2d9};
    return c>=160?map[c-160]:c;
}
// Small, bounded text decoder; not a general XML/HTML parser. Never runs entities.
constexpr void news_text(const char*in,char*out,size_t cap,bool iso){
    size_t n=0;bool tag=false;
    while(*in&&n+1<cap){
        unsigned cp=static_cast<unsigned char>(*in++);
        if(cp=='<'){tag=true;continue;}if(tag){if(cp=='>')tag=false;continue;}
        if(cp=='&'){
            char entity[16]{};size_t e=0;
            while(*in&&*in!=';'&&e+1<sizeof entity)entity[e++]=*in++;
            if(*in==';')++in;
            if(news_equal(entity,"amp"))cp='&';else if(news_equal(entity,"lt"))cp='<';
            else if(news_equal(entity,"gt"))cp='>';else if(news_equal(entity,"quot"))cp='"';
            else if(news_equal(entity,"apos"))cp='\'';else if(news_equal(entity,"nbsp"))cp=' ';
            else if(entity[0]=='#'){
                unsigned k=1,base=10;cp=0;if(entity[k]=='x'||entity[k]=='X'){base=16;++k;}
                bool valid=entity[k]!=0;
                for(;entity[k];++k){const char c=entity[k];unsigned v=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:99;
                    if(v>=base||cp>0x10ffff/base){valid=false;break;}cp=cp*base+v;}
                if(!valid)cp=' ';
            }else cp=' ';
        }else if(cp>=128){
            if(iso)cp=latin2(cp);
            else {
                unsigned count=cp>=0xc2&&cp<=0xdf?1:cp>=0xe0&&cp<=0xef?2:cp>=0xf0&&cp<=0xf4?3:0;
                if(!count){cp='?';}else{
                    unsigned min=count==1?0x80:count==2?0x800:0x10000;
                    cp&=(1U<<(6-count))-1;
                    bool valid=true;for(unsigned i=0;i<count;++i){unsigned b=static_cast<unsigned char>(*in);if((b&0xc0)!=0x80){valid=false;break;}++in;cp=(cp<<6)|(b&63);}
                    if(!valid||cp<min)cp='?';
                }
            }
        }
        if(cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff))cp='?';
        if(cp<32||(cp>=127&&cp<=160))cp=' ';
        if(cp==' '&&(n==0||out[n-1]==' '))continue;
        unsigned bytes=cp<0x80?1:cp<0x800?2:cp<0x10000?3:4;
        if(n+bytes>=cap)break;
        if(bytes==1)out[n++]=char(cp);
        else {out[n++]=char((bytes==2?0xc0:bytes==3?0xe0:0xf0)|(cp>>(6*(bytes-1))));
            for(unsigned i=bytes-1;i>0;--i)out[n++]=char(0x80|((cp>>(6*(i-1)))&63));}
    }
    if(n&&out[n-1]==' ')--n;
    if(cap)out[n]=0;
}
constexpr unsigned news_number(const char*&p,unsigned max_digits){unsigned v=0,n=0;while(*p>='0'&&*p<='9'&&n++<max_digits)v=v*10+unsigned(*p++-'0');return v;}
constexpr int64_t news_date(const char*p){
    while(*p&&*p!=',')++p;
    if(*p++!=',')return 0;
    while(*p==' ')++p;
    unsigned day=news_number(p,2);if(*p++!=' ')return 0;
    unsigned month=0;constexpr const char* months[]={"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
    for(unsigned i=0;i<12;++i)if(news_prefix(p,months[i]))month=i+1;
    if(!month)return 0;
    p+=3;if(*p++!=' ')return 0;
    unsigned year=news_number(p,4);if(year<1970||year>2100||*p++!=' ')return 0;
    const char*start=p;unsigned h=news_number(p,2);if(p-start!=2||*p++!=':')return 0;
    start=p;unsigned m=news_number(p,2);if(p-start!=2||*p++!=':')return 0;
    start=p;unsigned s=news_number(p,2);if(p-start!=2||*p++!=' '||h>23||m>59||s>59)return 0;
    int offset=0;
    if(*p=='+'||*p=='-'){int sign=*p++=='+'?1:-1;start=p;unsigned zh=news_number(p,2),zm=news_number(p,2);if(p-start!=4||zh>23||zm>59||*p)return 0;offset=sign*int(zh*3600+zm*60);}
    else if(!news_equal(p,"GMT")&&!news_equal(p,"UTC"))return 0;
    constexpr unsigned days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    unsigned max=days[month-1]+unsigned(month==2&&year%4==0&&(year%100!=0||year%400==0));
    if(!day||day>max)return 0;
    int y=int(year)-(month<=2);int era=y/400;unsigned yo=unsigned(y-era*400);
    unsigned doy=(153*(month>2?month-3:month+9)+2)/5+day-1;
    int64_t total=int64_t(era)*146097+yo*365+yo/4-yo/100+doy-719468;
    return total*86400+h*3600+m*60+s-offset;
}
constexpr bool news_fresh(int64_t published,int64_t now){return published>0&&now>1735689600&&published<=now+900&&published>=now-172800;}
struct RssItem {char title[256]{},description[512]{},link[384]{},date[64]{};};
class RssParser {
    char tag_[48]{};size_t tag_size_=0,pos_=0;
    unsigned field_=0,brackets_=0;bool in_tag_=false,cdata_=false,in_item_=false;
    constexpr void append(char c){
        char*dest=nullptr;size_t cap=0;
        if(field_==1){dest=item.title;cap=sizeof item.title;}if(field_==2){dest=item.description;cap=sizeof item.description;}
        if(field_==3){dest=item.link;cap=sizeof item.link;}if(field_==4){dest=item.date;cap=sizeof item.date;}
        if(dest&&pos_+1<cap){dest[pos_++]=c;dest[pos_]=0;}
    }
    constexpr bool tag_done(){
        if(news_equal(tag_,"item")){item={};in_item_=true;field_=0;return false;}
        if(news_equal(tag_,"/item")){bool ready=in_item_;in_item_=false;field_=0;return ready;}
        if(!in_item_)return false;
        const char* names[]={"title","description","link","pubDate"};
        for(unsigned i=0;i<4;++i){if(news_equal(tag_,names[i])){field_=i+1;pos_=0;}
            else if(tag_[0]=='/'&&news_equal(tag_+1,names[i]))field_=0;}
        return false;
    }
public:
    RssItem item;
    constexpr bool feed(char c){
        if(cdata_){
            if(c==']'){++brackets_;return false;}
            if(c=='>'&&brackets_>=2){for(unsigned i=2;i<brackets_;++i)append(']');brackets_=0;cdata_=false;return false;}
            while(brackets_){append(']');--brackets_;}append(c);return false;
        }
        if(in_tag_){
            if(c=='>'){in_tag_=false;return tag_done();}
            if(tag_size_+1<sizeof tag_){tag_[tag_size_++]=c;tag_[tag_size_]=0;}
            if(news_equal(tag_,"![CDATA[")){in_tag_=false;cdata_=true;brackets_=0;}
            return false;
        }
        if(c=='<'){in_tag_=true;tag_size_=0;tag_[0]=0;return false;}
        if(in_item_)append(c);
        return false;
    }
};
}
