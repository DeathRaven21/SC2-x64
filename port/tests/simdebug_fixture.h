#pragma once
#include "float_fixture.h"
#include <string>

namespace simdebug {
using U=std::uint32_t;
using floats::Bits;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline void Show(U v) { std::printf("%x,",v); }
inline constexpr const char* names[]={"SallyShears","KoreProfileStart","KoreProfileStop","BlingBling",
                                      "AddResearchPoints","ZeroExtraStorage"};
inline constexpr U count=sizeof(names)/sizeof(*names);

template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U n=argc>1 ? U(std::atoi(argv[1])):1024;
    for (U i=0;i<count;++i) d.CheckCommand(i);
    static constexpr const char* args[]={""," 5"," -27.95"," 6extra"," xx"," \"  +0015\""," 0",
                                         " 9999 extra"," \"\""," 1e3"," -182734905"};
    for (U i=0;i<n;++i) {
        std::string command=names[i%count];
        if (i&8) for (auto& c:command) if (c>='A' && c<='Z') c+=32;
        command+=args[(i/count)%(sizeof(args)/sizeof(*args))];
        if (i%17==0) command+="; SallyShears; AddResearchPoints 7";
        if (i%23==0) command+="; BlingBling; ZeroExtraStorage";
        d.Run(command.c_str(),i%7!=2,i%5==1 ? 3:(i/count)%3);
        d.Trace();
        std::puts("");
    }
    return 0;
}
} // namespace simdebug
