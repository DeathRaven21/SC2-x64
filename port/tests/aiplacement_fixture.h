#pragma once
#include "buildcheck_fixture.h"
#include <string>

namespace aiplacement {
using U=std::uint32_t;
using V=gpg::Vector3;
using Board=buildcheck::Board;
constexpr U population=15,slots=4;
constexpr U indices[]{2,5,9};
inline constexpr const char* init=R"lua(
brain={} other={}
setmetatable(brain,{__index=moho.aibrain_methods})
function sample(x,z)
    local function check(what,a,b)
        return brain:CanBuildStructureAt(what,{a,0,b}) and 'yes' or 'no'
    end
    result=table.concat({check('UnitName',x,z),check('unitname',6,6),
                         check('Alternate',10,9),check('UnderConstruction',8,8)},' ')
end
)lua";

inline void Configure(Board& b,U i) {
    if (i%13<5) {
        b.center={8,8};
        b.mobile=0;
        b.variation=10;
        b.layers=1;
        b.active=false;
        b.blockX=-1;
        b.primary={2,2,15,0,0,-50,50};
        b.restriction=(i%13==3)?0:1;
        std::fill_n(b.skirt,4,0);
        std::fill_n(b.heights,(placement::dim+1)*(placement::dim+1),256);
        b.fill=false;
    }
}
inline V Location(U i,U j) {
    if (i%13==0 || i%13==4) return {1,0,1};
    if (i%13==1 || i%13==2) return j==i%3 ? V{8,1,8}:V{1,0,1};
    if (i%7==0 && j<12) return {8,0,8};
    return buildcheck::Position(i,j);
}
inline U Flags(U i,U j) {
    if (i%13==1 || i%13==2) return 0;
    return buildcheck::Flags(i,j);
}
inline V Target(U i,U j) {
    if (i%13==4) return {1,0,1};
    if (j==1 && i%5!=0) return {8,1,8};
    return {float(2+(j*7+i)%11)+.25f,4,float(2+(j*3+i)%12)+.5f};
}
struct Reserve { int x,z; U unit,command; };
inline U Trace(U hash,int x,int z,U unit,U command) {
    for (U v:{U(x),U(z),unit,command}) hash=(hash^v)*16777619u;
    return hash;
}
template<class Driver> int Run(U n) {
    Driver d;
    for (U i=0;i<n;++i) {
        Board board(i);
        Configure(board,i);
        d.Start(i,board);
        V center{board.center.x,0,board.center.z};
        std::printf("%u ",i);
        for (int side:{3,2,1,0}) for (int pad:{0,1,-1})
            std::printf("%d",int(d.CheckSite(center,side,pad,board.noMass)));
        auto script=d.Script(board);
        std::printf(" %s ",script.c_str());
        Reserve list[]{{-2,7,slots,2},{3,1,0,0},{0,1,1,2},{-2,2,1,slots},{4,7,2,1},
                       {5,8,3,3},{-1,3,3,1},{3,1,2,1},{-1,3,0,i%4},{2,1,slots,slots}};
        for (auto entry:list) d.Register(entry);
        d.Show();
        if (i%3==2) d.Expire((i/3)%slots,(i/5)%slots);
        d.Show();
        for (V pos:{center,V{6,0,6},V{10,0,9},V{3,0,3},V{8,0,8}}) {
            std::printf("%d",int(d.CheckSite(pos,3,0,board.noMass)));
            d.Show();
        }
        std::printf(" %s\n",d.Script(board).c_str());
        d.Finish();
    }
    return 0;
}
} // namespace aiplacement
