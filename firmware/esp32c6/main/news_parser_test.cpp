#include "news_parser.hpp"
using namespace iskra;
constexpr bool rss_fields() {
    RssParser p;
    const char xml[]="<rss><channel><title>Channel</title><item><title><![CDATA[A &amp; B]]></title><description><![CDATA[<b>Opis</b> &#x142;]]></description><link>https://www.polsatnews.pl/wiadomosc/test</link><pubDate>Mon, 07 Dec 2026 12:24:00 +0100</pubDate></item></channel></rss>";
    bool ready=false;for(char c:xml){if(!c)break;if(p.feed(c)){ready=true;break;}}
    char out[64]{};news_text(p.item.title,out,sizeof out,false);
    if(!ready || !news_equal(out,"A & B"))return false;
    news_text(p.item.description,out,sizeof out,false);
    return news_equal(out,"Opis \xC5\x82") && news_date(p.item.date)==1796642640;
}
static_assert(rss_fields(),"Streaming RSS must extract item fields, CDATA, entities and timezone");
static_assert(news_date("Mon, 07 Dec 2026 11:24:00 GMT")==1796642640,"GMT timestamp must agree with offset date");
static_assert(news_date("Mon, 31 Feb 2026 12:00:00 GMT")==0,"Invalid date rejected");
static_assert(news_date("Mon, 07 Dec 2026 :24:00 +01")==0,"Truncated time rejected");
static_assert(news_fresh(1796642640,1796642640+172800),"48-hour boundary accepted");
static_assert(!news_fresh(1796642640,1796642640+172801),"Stale news rejected");
static_assert(!news_fresh(1796642640+901,1796642640),"Future news rejected");
constexpr bool encoding_and_bounds(){
    char out[8]{};
    news_text("\xF3&#x142;",out,sizeof out,true);
    if(!news_equal(out,"\xC3\xB3\xC5\x82"))return false;
    char tiny[2]{};news_text("\xC5\x82",tiny,sizeof tiny,false);
    return tiny[0]==0;
}
static_assert(encoding_and_bounds(),"ISO-8859-2 and entities convert without partial UTF-8 output");
constexpr bool oversized_field(){
    RssParser p;for(char c:"<item><title>")if(c)p.feed(c);
    for(unsigned i=0;i<10000;++i)p.feed('x');
    bool done=false;for(char c:"</title><description>still parsed</description></item>")if(c)done=p.feed(c)||done;
    return done&&news_equal(p.item.description,"still parsed")&&p.item.title[sizeof p.item.title-1]==0;
}
static_assert(oversized_field(),"Oversized fields must not corrupt following fields");
