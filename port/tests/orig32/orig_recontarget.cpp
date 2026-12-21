#include "recon_target_host.h"

namespace reconTarget {
struct Driver : Original {
    using Original::Original;
    void FromSquad(U kind,U metric,U side,bool attack,Point point) {
        std::memcpy(reinterpret_cast<void*>(actor+0xb0),&point,sizeof point);
        auto unit=Call(0x843ab0,{0,0,0,0,0,platoon.Obj()},{P(&category),metric,kind,side,attack});
        Value(unit?Word(unit+0x198):0);
    }
    void Select(U kind,U metric,U side,bool attack,Point p,float range) {
        auto unit=Call(0x8435d0,{0,kind},{platoon.Obj(),P(&category),metric,side,attack,P(&p),Bits(range)});
        Value(unit?Word(unit+0x198):0);
    }
};
} // namespace reconTarget
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    porder::Prepare();
    spatial32::Prepare();
    int result=reconTarget::Cases<reconTarget::Driver>(argc>1?std::atoi(argv[1]):512);
    porder::Finish();
    return result;
}
