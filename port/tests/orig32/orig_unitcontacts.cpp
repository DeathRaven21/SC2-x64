#include "blueprint.h"
#include "../unitcontacts_fixture.h"
#include <vector>

namespace unitcontacts {
struct Original {
    script32::State vm;
    std::vector<U> space=std::vector<U>(0x50180/4);
    U unit[0x800/4]{},agent[0xd0/4]{},config[0x38/4]{},props[Count][0x300/4]{};
    Original() {
        Call(0xb58b20,{0,P(space.data())+0x280b8});
        blueprint32::Run(vm,Script());
        blueprint32::Get(P(vm.wrapper),unit+0x28/4,"walker");
        for (int i=0;i<Count;++i)
            blueprint32::Get(P(vm.wrapper),props[i]+0x20/4,("p"+std::to_string(i)).c_str());
        agent[2]=P(config);
        config[0x30/4]=Bits(91);
    }
    ~Original() {
        blueprint32::Release(unit+0x28/4);
        for (auto& p:props) blueprint32::Release(p+0x20/4);
    }
    void Add(int i,Box b) {
        auto* p=props[i];
        p[0xa8/4]=Bits(b.x);p[0xb0/4]=Bits(b.z);
        p[0x24c/4]=Bits(b.loX);p[0x250/4]=Bits(800);p[0x254/4]=Bits(b.loZ);
        p[0x258/4]=Bits(b.hiX);p[0x25c/4]=Bits(900);p[0x260/4]=Bits(b.hiZ);
        Check(Call(0x83c350,{P(p)},{P(space.data())})&255);
    }
    bool Remove(int i) {
        return Call(0x83c390,{0,0,P(space.data()),0,P(props[i])})&255;
    }
    void Query(float x,float z,float r,U mask,bool use) {
        unit[0x768/4]=use ? P(agent):0;
        config[0]=Bits(r);
        agent[3]=Bits(x);agent[4]=Bits(z);agent[0xcc/4]=mask;
        Call(0x83c550,{0,P(unit)},{P(space.data())});
        Check(!vm.Top());
    }
    void Direct(bool withUnit) {
        Call(0x807700,{0,P(props[0])},{withUnit ? P(unit):0});
        Check(Remove(Count-1));
        Call(0x807650,{0,0,0,0,P(props[Count-1])});
        Call(0x8076d0,{0,P(props[Count-1])});
        Check(!props[Count-1][0x2e8/4]);
        Add(Count-1,{400,400,400,400,401,401});
    }
    std::string Result() {
        auto text=blueprint32::Result(vm);
        blueprint32::Run(vm,"result=''");
        return text;
    }
};
} // namespace unitcontacts

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return unitcontacts::Run<unitcontacts::Original>(argc,argv);
}
