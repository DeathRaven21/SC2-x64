#pragma once
#include <vector>

namespace soundtest {
struct RequestData {
    const char* name;
    U kind;
    Point point;
    float value;
};
inline RequestData Input(U i) {
    static const char* names[]{"MUSIC","room","D_long_event_path_for_spatial_audio","F","planet","C","test","D"};
    static const U kinds[]{8,4,1,0,16,1,12,5};
    U j=(i+attempt)%8;
    Point p{j==2?3.f:.125f*i,.25f,4};
    return {names[j],kinds[j],p,float(int(i)-3)*.375f};
}
inline void ListenerData(const void* p,const void* v,const void* f,const void* u) {
    for (auto* part:{p,v,f,u}) std::printf(" %08x",part?Hash(part,sizeof(Point)):0u);
}

template<class Driver> int RunQueue(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):256;
    Driver driver;
    volumes[2]=0;
    for (attempt=0;attempt<n;++attempt) {
        std::printf("\n%u",attempt);
        driver.Begin(int(attempt%4)-1);
        driver.Lock(false);
        driver.Queue(attempt%11);
        driver.Update(.25f);
        if (attempt&1) {
            driver.Lock(true);
            driver.Queue(5);
            driver.Update(.75f);
            driver.Lock(false);
        }
        driver.Update(.75f);
        driver.Update(.75000006f);
        driver.Process(1.f);
        driver.Queue(0);
        driver.Trace();
        driver.Lock(true);
        driver.Queue(303);
        driver.Trace();
        driver.End();
    }
    return 0;
}
} // namespace soundtest
