#include "navcontrol.h"
namespace navcontrol {
struct Control : Original {
    using Original::Original;
    void Run(const Frame& t) {
        if (!t.air) {
            switch (t.op%4) {
            case 0:Invoke(0x20,{U(t.mu)});break;
            case 1:Log(Invoke(0x1c));break;
            case 2:Log(Invoke(0x70));break;
            case 3:Invoke(0x24);break;
            }
            return;
        }
        U xz[]{Bits(t.point.x),Bits(t.point.z)};
        switch (t.op) {
        case 0:Log(Invoke(0x0c,{P(&t.point),U(t.mu)}));break;
        case 1:Log(Invoke(8,{P(xz),U(t.mu)}));break;
        case 2:case 3:case 4:Log(Invoke(0x10,{P(area),U(t.mu)}));break;
        case 5:Invoke(0x18,{tgt});break;
        case 6:Invoke(0x18,{0});break;
        case 7:Log(Invoke(0x1c));break;
        case 8:Log(Invoke(0x14,{P(&t.point)}));break;
        case 9:Invoke(0x24);break;
        case 10:Log(Invoke(0x70));break;
        case 11:case 12:Log(Call(0x6621f0,{0,n+12}));break;
        default:Invoke(0x20,{U(t.mu)});break;
        }
    }
};
} // namespace navcontrol
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    navcontrol::Prepare();
    return navcontrol::Run<navcontrol::OriginalEngine,navcontrol::Control>(argc,argv);
}
