#pragma once
#include <atomic>
#include <cstdint>
namespace iskra {
class News {
    std::atomic<bool> busy_{false},done_{false};
    char *result_=nullptr;
    static void worker(void*);
    void fetch();
public:
    enum Scope { Poland, World, Warsaw, All };
    Scope scope=Poland;uint32_t generation=0;char call_id[96]{};bool ok=false;
    bool start(const char*call,uint32_t session,Scope requested);
    bool busy()const{return busy_;}
    bool poll(){return done_.exchange(false);}
    const char* result()const{return result_?result_:"{\"ok\":false,\"reason\":\"news_unavailable\"}";}
    void release();
};
}
