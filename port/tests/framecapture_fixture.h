#pragma once
#include "float_fixture.h"
#include <string>

namespace framecapture {
using U=unsigned;
using floats::Print;
inline void Check(bool ok) { if (!ok) std::abort(); }
struct Trial {
    U i;
    int remaining=int(i%6)-2;
    int start=i%13==5?0x7fffffff:int(i*73)-15;
    std::string folder=i%5?"sample/"+std::string(i%39,'t'):"";
    std::string stamp=i%17?"sim_"+std::to_string(i)+"_recording_":"";
};
inline void Filename(U id,const char* path) {
    std::printf("write%u[%s] ",id,path);
}
template<class Host> int Run(int argc,char** argv) {
    Host host;
    U count=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        host.Begin(Trial{i});
        for (U j=0;j<5;++j) {
            U target=(i+j)%3;
            host.Capture((i+j)%6!=1,target,j/2==0?1u:2u+(j&1));
        }
        std::putchar('\n');
    }
    host.Finish();
    return 0;
}
} // namespace framecapture
