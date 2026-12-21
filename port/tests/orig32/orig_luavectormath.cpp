#include "lua_vector_vm.h"
#include "../luavectormath_fixture.h"

namespace luavectors {
using floats::Bits;
struct OriginalMath : Original {
    OriginalMath() : Original(26) {
        for (U init:{0x1098040,0x1098070,0x1098090,0x10980b0,0x10980d0,0x10980f0,0x1098110})
            Call(init);
        for (U addr:{0x15a0594,0x15a05b8,0x15a05ac,0x15a05a8,0x15a0580,0x15a0590,0x15a05bc})
            floats::Print(*At<float>(addr));
        std::puts("");
    }
    void ArcSine(float x) {
        floats::Print(CallF(0x7eb770,{},{Bits(x)}));
        Call(0x50df20,{},{L,Bits(x)});
        Check(Call(0xee79b0,{},{L})==1 && vm.Top()==2);
        U arg[2]{P(vm.wrapper),2};
        floats::Print(CallSSE(0x50dc90,{P(arg)}));
        Call(0x426690,{},{L,2});
    }
    void Helpers(Sample s) {
        U a=P(s.a),b=P(s.b),q=P(s.q);
        floats::Print(CallF(0x50da30,{},{Bits(s.cosine)}));
        floats::Print(CallF(0x50da50,{},{Bits(s.angle)}));
        floats::Print(CallF(0x50da60,{},{Bits(s.angle)}));
        for (U f:{0x50da70,0x50dac0}) {
            float out[4]{};
            Check(Call(f,{0,0,0,0,P(out),b},{Bits(s.angle)})==P(out));
            floats::Print(out);
        }
        for (U f:{0x50db10,0x50db90,0x50dc10}) {
            float out[3]{};
            Check(Call(f,{P(out),q})==P(out));
            floats::Print(out);
        }
        floats::Print(CallF(0x50dd50,{0,a}));
        floats::Print(CallSSE(0x50dd60,{b,a}));
        floats::Print(CallSSE(0x50dd90,{a}));
        floats::Print(CallSSE(0x50ddb0,{b,a}));
        floats::Print(CallF(0x50dde0,{a}));
        floats::Print(CallF(0x50de10,{b,a}));
        floats::Print(CallF(0x50de50,{0,a}));
        floats::Print(CallF(0x50de80,{b,a}));
        floats::Print(CallSSE(0x50dec0,{b,a}));
        floats::Print(Call(0x50dcd0,{0,0,0,0,a},{Bits(s.magnitude)})&255);
        floats::Print(s.a);
    }
};
} // namespace luavectors

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return luavectors::TestMath<luavectors::OriginalMath>(argc>1 ? std::atoi(argv[1]) : 128);
}
