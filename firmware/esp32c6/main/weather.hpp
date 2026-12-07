#pragma once
#include <atomic>
#include <stdint.h>
namespace iskra {
class Weather {
    std::atomic<bool> busy_{false},done_{false};
    static void worker(void *arg);
    void fetch();
public:
    char result[2300]{};
    char call_id[96]{};
    uint32_t generation=0;
    unsigned period=0; // 0=current, 1=today, 2=tomorrow
    bool start(const char *call,uint32_t session,unsigned requested_period);
    bool busy()const{return busy_;}
    bool poll(){if(!done_.exchange(false))return false;busy_=false;return true;}
};
}
