#include "platoon.h"
#include "../flagplatoon_fixture.h"

namespace flagplatoon {
using bvser32::Word;
struct Original {
    platoon32::World world;
    unit32::Unit units[4];
    platoon32::Platoon p[3];
    platoon32::UnitSet selection;
    Original() {
        for (U i=0;i<4;++i) {
            Word(units[i].Obj()+0x198)=0x400000+i;
            Word(units[i].Obj()+0x1b0)=P(world.army);
        }
    }
    void Add(U j,U kind,bool flag) {
        p[j].Init(world,"task","","");
        p[j].Add(kind,"None");
        p[j].At(0x130)=0x010100|U(flag);
    }
    void Assign(U owner,U kind,U j) {
        Call(0x8421d0,{0,0,0,0,0,kind},{p[owner].Obj(),units[j].Obj()});
    }
    void Select(U j) {
        Word(selection.end)=units[j].Entity();
        selection.end+=4;
    }
    void SelectRemaining(U j) {
        selection.end=selection.start;
        Select(j);
    }
    void Execute() {
        Call(0x861f20,{0,0x18e4744},{P(&world.sim),0,0,0,P(&selection)});
    }
    void Trace() {
        for (auto& g:p) std::printf("%x ",g.At(0x130));
        std::puts("");
    }
};
} // namespace flagplatoon

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    platoon32::Register();
    Call(0x107f170);
    aibrain32::Check(bvser32::Word(0x18e4750)==0x855c00);
    auto result=flagplatoon::Cases<flagplatoon::Original>(argc,argv);
    Call(0x10b11a0);
    Call(0x10b1060);
    Call(0x10b0fa0);
    return result;
}
