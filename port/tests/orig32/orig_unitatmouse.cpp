#include "script_state.h"
#include "bvser.h"
#include "../unitatmouse_fixture.h"

namespace unitatmouse {
using bvser32::Word;
struct Original {
    script32::State vm;
    U view[0x550/4]{},driver[0x70/4]{},marshaller[2]{};
    U manager[18]{},self=P(manager);
    U rules[16]{},catalog[2]{P(rules)};
    U vt[5]{},blueprint[0x900/4]{};
    U info[16]{},mapref[2]{},map[0x1578/4]{};
    std::uint16_t heights[65*65]{};
    U heightmap[3]{P(heights),65,65};
    static void __thiscall Send(U,U* msg) {
        Wire(reinterpret_cast<const char*>(msg[0]),msg[1]-msg[0]);
    }
    static U __thiscall Find(U* rules,U key) {
        Lookup(reinterpret_cast<const char*>(Word(key+24)<16?key+4:Word(key+4)));
        return rules[1];
    }
    Original() {
        manager[17]=P(reinterpret_cast<void*>(Send));
        Call(0x7f0970,{P(marshaller),P(&self)});
        driver[0]=0x13808a4;
        driver[0x28/4]=P(marshaller);
        driver[0x60/4]=1;
        Word(0x18f0698)=P(driver);
        rules[15]=P(reinterpret_cast<void*>(Find));
        catalog[1]=P(blueprint);
        vt[4]=0x5a7620;
        blueprint[0]=P(vt);
        view[0x30/4]=P(catalog);
        view[0x34/4]=P(info);
        info[0x34/4]=P(mapref);
        mapref[1]=P(map);
        map[0]=P(heightmap);
        Check(!Word(0x18ed324));
        Call(0x1088270);
        Call(0x1088280);
        U f=Word(0x1528298);
        std::printf("%s %s %s\n",reinterpret_cast<char*>(Word(f+4)),
                    reinterpret_cast<char*>(Word(f+8)),reinterpret_cast<char*>(Word(f+12)));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
    }
    ~Original() {
        Word(0x18ca63c)=Word(0x18f0698)=0;
        Call(0x10ba620);
        Check(!Word(0x18ed324));
    }
    void Test(const Plan& p) {
        Word(0x18ca63c)=p.active?P(view):0;
        std::memcpy(view+0x510/4,p.cursor,12);
        Call(0x4058a0,{0,P(blueprint+2)},{P(p.name)});
        blueprint[0x7b4/4]=p.mobile;
        blueprint[0xdc/4]=p.x+(p.z<<8);
        Check(!vm.Run(p.script) && !vm.Top() && !driver[0x30/4]);
        Call(0x4034a0,{0,P(blueprint+2)});
    }
};
} // namespace unitatmouse
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    Call(0x1066560);
    return unitatmouse::Run<unitatmouse::Original>(argc,argv);
}
