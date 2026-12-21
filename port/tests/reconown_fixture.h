#pragma once
#include "reconcreate_fixture.h"

namespace reconown {
using namespace reconcreate;
struct Constant {
    U active,tag,control,fake;
    float weights[3];
    U ready;
    static Constant Sample(U word) {
        U token=(word>>3)%3;
        return {word&1,token,0,(word>>1)&1,
            {float(word%17),float(word%35)*.125f,-float(word%57)*.0625f},(word>>2)&1};
    }
    void Show() const {
        Print(active&255);Print(tag);Print(fake&255);
        for (float w:weights) Print(Bits(w));
        Print(ready&255);
    }
};
static_assert(sizeof(Constant)==32);
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    Host host;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        host.Assign(Constant::Sample(i),Constant::Sample(i*0xfe14158du));
        host.Grid(1u<<(i%3),i%6,i%9==0);
        host.Delete(i%2);
        std::puts("");
    }
    return 0;
}
} // namespace reconown
