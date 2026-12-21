#pragma once
#include "effectmanager_fixture.h"
#include "float_fixture.h"
#include <limits>
#include <vector>

namespace fxconsole {
using namespace emgr;
inline const char* names[]{"efx_NewEmitter","efx_AttachEmitter"};
inline void Parameter(float x,float y,float z) {
    std::printf(" P%08x.%08x.%08x",floats::Bits(x),floats::Bits(y),floats::Bits(z));
}
inline void Attached(U entity,U id,int bone) {
    std::printf(" E%u",entity);
    Placement('a',id,bone);
}
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    Driver::Setup();
    for (U n=0;n<count;++n) {
        std::printf("%u",n);
        {
            Driver d(n%4);
            float p[]{float(n%11)-5.25f,-3.5f,float(n%7)*1.25f};
            d.Blank(p);
            if (n%7==1) p[n%3]=std::numeric_limits<float>::quiet_NaN();
            const char* ids[]{"1","2","3","4-long-emitter-blueprint","5","6","7","miss"};
            const char* bones[]{"-2","-1","missing","hardpoint-with-long-name"};
            std::vector<const char*> args{names[0]};
            if (n%11) args.push_back(ids[n%8]);
            if (n%3==1) args.push_back("ignored");
            d.Execute(0,args,p,n%5);
            args={names[1]};
            if (n%13) args.push_back(bones[n%4]);
            for (U i=0;i<n%6;++i) args.push_back(ids[(n+3*i)%8]);
            d.Execute(1,args,p,n%5);
            d.Collect();
        }
        std::puts("");
    }
    Driver::Finish();
    return 0;
}
} // namespace fxconsole
