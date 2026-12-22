#include "platoon_lua.h"
#include "../platoonsquadlua_fixture.h"

namespace platoonsquadlua {
using bvser32::Word;
struct Original : platoonlua32::World<> {
    U stage[5]{};
    U root=0;
    Original() : World(init) {
        Call(0x408d00,{P(stage)});
        self.At(0xf0)=P(stage);
        root=Call(0xefe00e,{},{0x44});
        Call(0x9008f0,{0,p[0].Obj()},{root});
        p[0].At(0x100)=root;
        p[0].Add(2,"None");
        for (U j=count;j-->0;)
            Call(0x8421d0,{0,0,0,0,0,squad[j]},{p[0].Obj(),units[j].Obj()});
    }
    ~Original() {
        p[0].At(0x100)=0;
        Call(0x900960,{0,root},{1});
        self.At(0xf0)=0;
        Call(0x408d40,{},{P(stage)});
    }
    void Trial(Scene s) {
        for (U j=0;j<count;++j) {
            U u=units[j].Obj();
            auto pos=s.Pos(j);
            std::memcpy(reinterpret_cast<void*>(u+0xb0),&pos,12);
            Word(u+0x318)=s.States(j);
            Word(u+0x18c)=U(s.Dead(j))<<8;
        }
        U thread=Word(root+0xc);
        Word(thread+0x14)=81;
        Run("sample("+std::to_string(s.i)+")");
        std::printf("%u %u %s\n",Word(root+0x40),Word(thread+0x14),Result().c_str());
    }
};
} // namespace platoonsquadlua

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    platoonlua32::Prepare({0x107ee50,0x107ee60,0x107ee70,0x107ee80,0x107eed0,0x107eee0,0x107eef0,0x107ef00});
    for (std::uint32_t f:{0x1084420,0x1084440,0xb661b0}) Call(f);
    return platoonsquadlua::Cases<platoonsquadlua::Original>(argc,argv);
}
