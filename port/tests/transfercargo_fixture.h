#pragma once
#include "unittransfer_fixture.h"

namespace transfer {
inline const char* const tags[]={"old1","old2","old3","new1","new2","new3"};
inline constexpr char cargoScript[]=R"(
function passenger(key)
 return {
  OnAddToStorage=function(self,which) result=result.."+"..key..which.label end,
  OnRemoveFromStorage=function(self,which) result=result.."-"..key..which.label end,
  label=key
 }
end
actor.OnTransportAttach=function(self,bone,unit) result=result.."@"..bone..unit.label end
old1=passenger("a") old2=passenger("b") old3=passenger("c")
new1=passenger("d") new2=passenger("e") new3=passenger("f")
)";
struct CargoTrial : Trial {
    explicit CargoTrial(U index):Trial(index) {}
    bool Stored(U j) const { return (n>>j)&1; }
    bool Mobile(U j) const { return !Stored(j) && ((n>>3)%4!=j); }
    int Parent(U j) const { return int((j+n/7)%3); }
    int Child(U j) const { return int(10+j); }
    U Id(U j) const { return 12-j; }
    bool Killed(U j) const { return n%9==7 && j==1; }
    bool DestroyedCargo(U j) const { return n%11==5 && j==2; }
    bool Denied(U j) const { return (n%8)==j || (n%23==20 && j==3); }
};
template<class T> int CargoCases(int argc,char** argv) {
    U count=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        anires::sequence=i;
        CargoTrial q(i);
        std::printf("%u ",i);
        T test(q);
        test.MoveCargo(q);
        test.Trace();
    }
    return 0;
}
} // namespace transfer
