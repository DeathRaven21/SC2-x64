#pragma once
#include "float_fixture.h"
#include <string>

namespace physcommands {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline constexpr const char* keys[]={"sim_Gravity","sim_WaterDensity","sim_AirDensity"};
inline constexpr const char* funcs[]={"PhysicsSetGravity","PhysicsSetWaterDensity","PhysicsSetAirDensity"};

template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])):1024;
    static constexpr const char* args[]={""," 4.875"," -1.625"," 1e-2"," 0"," 42suffix"," xxx",
        " \"\""," missing_and_deliberately_long"," \" 1.2345\""," -.55"," 1.00001"};
    static constexpr const char* values[]={"0","3.14","-6.25","'8.5'","nil","true","{}","'abc'","","42,7"};
    for (U i=0;i<n;++i) {
        auto k=i%3;
        std::string text=keys[k];
        text+=args[(i/3)%12];
        if (i%5==0) text+="; "+std::string(keys[(k+1)%3]);
        d.Execute(text.c_str(),(i/17)%4!=3);
        d.Trace();
        d.Script((std::string(funcs[k])+"("+values[(i/3)%10]+")").c_str());
        d.Trace();
        std::puts("");
    }
    return 0;
}
} // namespace physcommands
