#pragma once
#include <map>
#include <string>

namespace soundtest {
using Tags=std::map<std::string,std::string>;
template<class Driver> int TestAmbient(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):256;
    EventSystem sys;
    InitEvents(sys);
    Driver driver;
    for (int n=0;n<count;++n) {
        attempt=U(n);
        randomValue=attempt*43%100;
        volumes[2]=n%17?1.f:0.f;
        std::printf("\n%u",attempt);
        for (auto& e:sys.events) e.state=1;
        driver.Begin(sys);
        driver.Controls("category with long name",float(n%10)*.125f);
        driver.Controls("SoundFX",.625f);
        driver.Controls("missing",1);
        driver.Effects(n&2);
        driver.Play();
        driver.Set(0,2,{{"motor","B_event"},{"idle","C_long_event_path_with_name"}});
        driver.Set(1,4,{{"spin","D_spin"}});
        driver.Tick(2);
        driver.Frame(.25f);
        driver.Frame(.5f);
        for (auto& e:sys.events) e.state&=~16u;
        driver.Tick(2);
        driver.Set(0,2,{{"a","A"},{"motor","E_replacement"},{"zap","F"}});
        driver.Frame(.75f);
        driver.Set(1,1,{{"spin","D_spin"}});
        driver.Frame(1);
        driver.Tick(2);
        driver.Set(0,2,{{"motor","G"},{"zap","F"}});
        driver.Frame(.25f);
        driver.Frame(1);
        driver.Tick(2);
        for (auto& e:sys.events) {
            std::printf(" *%08x",Hash(&e.point,sizeof e.point));
            e.Complete(4);
        }
        driver.End();
        driver.Tick(0);
    }
    return 0;
}
} // namespace soundtest
