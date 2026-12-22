#include "platoon_lua.h"
#include "../platoonformationlua_fixture.h"

namespace platoonformationlua {
using bvser32::Word;
struct Original : platoonlua32::World<count,1> {
    U stage[5]{},bp[4][0x60/4]{};
    Original() : World(init) {
        Call(0x408d00,{P(stage)});
        self.At(0xf0)=P(stage);
        for (U i=0;i<4;++i) {
            Word(P(bp[i])+32)=15;
            platoon32::Assign(P(bp[i])+8,ids[i]);
            bp[i][0x5c/4]=32+i;
        }
        aibrain32::PutCategory(vm,world.sim.rules,"mobile",{32,33});
        aibrain32::PutCategory(vm,world.sim.rules,"all",{32,33,34,35});
        p[0].Add(0,"None");
        for (U j=count;j-->0;) Call(0x8421d0,{},{p[0].Obj(),units[j].Obj()});
    }
    ~Original() {
        for (auto& data:bp) Call(0x4034a0,{0,P(data)+8});
        self.At(0xf0)=0;
        Call(0x408d40,{},{P(stage)});
    }
    static void Dump(U group) {
        std::printf("[%s,%s]",platoon32::Text(group+0x68),platoon32::Text(group+0x84));
        for (U slot=Word(group+0x38);slot<Word(group+0x3c);slot+=4) {
            U squad=Word(slot);
            std::printf(" %u/%s/",Word(squad+0x28),platoon32::Text(squad+0x2c));
            for (U u=Word(squad+8);u<Word(squad+12);u+=4) {
                aibrain32::Check(Word(Word(u)+0x880)==group);
                std::printf("%u,",Word(Word(u)+0x190)-0x400000);
            }
        }
    }
    void Trial(Scene s) {
        for (U j=0;j<count;++j) {
            U u=units[j].Obj(),flags=s.Flags(j);
            auto pos=s.Position(j);
            std::memcpy(reinterpret_cast<void*>(u+0xb0),&pos,12);
            Word(u+0x19c)=P(bp[s.Type(j)]);
            Word(u+0x18c)=U(flags==1)+(U(flags==2)<<8);
            Word(u+0x1a8)=U(flags==3)<<8;
            Word(u+0x318)=U(flags==4)<<14;
        }
        Run("sample("+std::to_string(s.i)+")");
        aibrain32::Check(world.army[0x2c4/4]==P(world.list+2));
        auto group=world.list[1];
        std::printf("%s ",Result().c_str());
        Dump(group);Dump(p[0].Obj());std::putchar('\n');
        Call(0x80efd0,{0,side},{group});
        Call(0x408ec0,{0,P(stage)});
        aibrain32::Check(world.army[0x2c4/4]==P(world.list+1));
    }
};
} // namespace platoonformationlua

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    platoonlua32::Prepare({0x107eea0,0x107eeb0,0x107eec0});
    Call(0x107ed30);
    return platoonformationlua::Cases<platoonformationlua::Original>(argc,argv);
}
