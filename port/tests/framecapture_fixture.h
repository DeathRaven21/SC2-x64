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
struct Picture {
    U i;
    int rows=i%29?int(i%4)+1:0,columns=i%37?int(i%7)+1:0;
    int row=int(i%9)-2,column=int(i%11)-1;
    unsigned sequence=(i%17?i:0x80000000u)+i;
    bool single=i%2!=0;
    float matrix[16]{};
    void Prepare() {
        floats::Random r{0x6c17ed93u+i};
        if (i%5) {
            for (float& e : matrix) e=r.Value();
        } else if (i%35) {
            matrix[0]=.76f;
            matrix[5]=.4f;
            matrix[11]=-9.999f;
            matrix[14]=-1.f;
            matrix[15]=10.f;
        }
    }
};
inline U queries=0;
inline std::string Directory() {
    return ++queries%2?"short/":"second path/with more characters/";
}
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
        Picture picture{i};
        picture.Prepare();
        host.Projection(picture);
        queries=0;
        host.Snapshot(picture,i%4!=1,2+i%3,1+i%3);
        Check(queries==1+U(picture.single));
        std::putchar('\n');
    }
    host.Finish();
    return 0;
}
} // namespace framecapture
