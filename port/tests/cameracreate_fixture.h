#pragma once
#include "camref_fixture.h"
#include "cameradefaults_fixture.h"

namespace camcreate {
using camref::Check;
using camref::U;
using floats::Print;

template<class Host> int Cases(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    Host h;
    for (U i=0;i<n;++i) {
        Print(i);
        h.Script(camdefaults::Script(int(i)));
        U count=1+i%7;
        for (U j=0;j<count;++j) {
            const char* names[]{"WorldCamera","MiniMap","SecondaryCameraNameLong",""};
            auto name=names[(i+j)%4];
            bool script=(i*3+j)%5<3;
            h.Create(j,name,script,int(i*16+j));
            if (script) h.Script(std::string("assert(type(GetCamera('")+name+"'))=='table')");
        }
        if (i%4==1) h.Reset(count);
        if (i%5) h.Destroy((i*5+1)%count,i%4);
        h.Finish(count);
        std::puts("");
    }
    return 0;
}
} // namespace camcreate