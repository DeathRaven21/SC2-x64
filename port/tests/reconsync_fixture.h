#pragma once
#include "float_fixture.h"
#include <array>
#include <initializer_list>
namespace reconsync {
using U=std::uint32_t;
inline constexpr U n=5;
inline constexpr U ids[n]={0x2fffffff,0x30000000,0x31000012,0x3fffffff,0x40000000};
inline constexpr char setup[]=R"lua(
result=''
current={}
other1={}
other3={}
function current:OnLayerChange(new,old)
    assert(self==current)
    result=result..'['..old..'>'..new..']'
end
)lua";
inline void Check(bool v) { if (!v) std::abort(); }
inline void WordOut(U a) { std::printf("%08x",a); }
struct Data {
    U flags,layer;
    float now[7],pending[7],scale,next;
    unsigned count;
    Data(U i,floats::Random& r) : flags(r.Next()),layer((i%7)==6?99:i%6 ? 1u<<((i%6)-1) : 0u) {
        for (auto& x:now) x=r.Value();
        for (auto& x:pending) x=r.Value();
        scale=r.Value();next=r.Value();
        if (i%5==0) scale=next=now[1]=pending[0]=floats::FromBits(0x7f801357);
        count=i%5;
    }
};
template<class System> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    floats::Random r{0x67c320};
    for (U i=0;i<count;++i) {
        System sim;
        for (U j=0;j<3;++j) sim.Step(Data(i+j,r));
        sim.Results();
        std::putchar('\n');
    }
    return 0;
}
} // namespace reconsync
