#include "shader_library.h"
#include "../bloomkernel_fixture.h"

namespace bloomkernel {
using floats::Bits;
struct Original {
    struct Output {
        U samples[64]{};
        U after=0x7ac83259;
        void Report(U size) {
            Check(after==0x7ac83259);
            for (U j=size*4;j<64;++j) Check(!samples[j]);
            Print(samples);
            std::memset(samples,0,sizeof samples);
        }
    };
    static void CheckKernel(float x,float y,float sigma,U width,U height,float gain) {
        Print(CallF(0x9fc7c0,{},{Bits(x),Bits(y),Bits(sigma)}));
        Output out;
        Call(0x9fc9a0,{width,height},{Bits(gain),P(&out)});
        out.Report(13);
        Call(0x9fcc70,{width,height},{P(&out)});
        out.Report(9);
        Call(0x9fcd50,{width,height},{P(&out)});
        out.Report(16);
        Call(0x9fce60,{P(&out),width},{height});
        out.Report(8);
    }
    static void Defines(U i,U n) {
        sh32::Define values[4]{};
        for (U j=0;j<n;++j) {
            stats32::Init(values[j].key,Name(i+j).c_str());
            stats32::Init(values[j].value,Value(i+j).c_str());
        }
        U first=P(values),last=P(values+n);
        U defs[]={0,first,last,last};
        do {
            Call(0x9fd000,{0,0,0,0,P(defs)});
            auto count=(defs[2]-first)/sizeof(*values);
            Print(U(count));
            Check(defs[1]==first && defs[3]==last && count==(n?n-1:0));
            for (U j=0;j<count;++j)
                Check(values[j].key.c_str()==Name(i+j) && values[j].value.c_str()==Value(i+j));
        } while (n--);
    }
};
} // namespace bloomkernel
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return bloomkernel::Run<bloomkernel::Original>(argc,argv);
}
