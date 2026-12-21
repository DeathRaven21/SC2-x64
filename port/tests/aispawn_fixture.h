#pragma once
#include "buildcheck_fixture.h"
#include <memory>
#include <string>

namespace aispawn {
using U=std::uint32_t;
using buildcheck::Board;
constexpr auto init=R"lua(
brain={calls=0}
setmetatable(brain,{__index=moho.aibrain_methods})
other={}
created={}
function brain:OnUnitCapLimitReached() self.calls=self.calls+1 end
function run(i,x,z)
    brain.calls=0
    local unit=brain:CreateResourceBuildingNearest("extractor",x,z)
    assert(unit==nil or unit==created)
    result=(unit and "created" or "nil")..":"..brain.calls
end
)lua";
template<class Driver> void Deposits(Driver& d) {
    for (int j=0;j<72;++j) {
        int x=1+2*(j%6),z=1+2*(j/6%6);
        d.Add(1+j/36,{x,z,x+2,z+2});
    }
}
inline bool Ignore(U i) { return i%9!=0; }
inline U Ordinal(U i) { return 32+(i&1); }
inline std::string Script(U i) {
    if (i%13==0) return "run(0,7,7)";
    if (i%17==0) return "run(0,'3.5',nil)";
    return "run("+std::to_string(i)+","+std::to_string(i%19)+".5,"+std::to_string((i*37)%21)+")";
}
inline void Output(U i,U queries,const std::string& lookup,const std::string& value,
                   U calls,const float* pose,bool a,bool b,int mode,bool flag) {
    std::printf("%u %u %s %s %u %d%d%d%d ",i,queries,lookup.c_str(),value.c_str(),calls,a,b,mode,flag);
    for (int j=0;j<7;++j) placement::Word(placement::Bits(pose[j]));
    std::puts("");
}
template<class Driver> int Cases(U n) {
    auto test=std::make_unique<Driver>();
    for (U i=0;i<n;++i) {
        Board board(i);
        if (i%6) {
            board.primary={2,2,std::uint8_t(i&2 ? 15:13),0,0,-50,50};
            board.active=i&4;
            board.water=4;
            board.layers=15;
            board.variation=8;
            board.mobile=0;
            board.restriction=(i%11 ? 2+int(i&1):0);
            board.blockX=-1;
            std::fill_n(board.skirt,4,0.f);
            if (i%5) std::fill_n(board.heights,17*17,256);
        }
        test->Step(i,board);
    }
    return 0;
}
} // namespace aispawn
