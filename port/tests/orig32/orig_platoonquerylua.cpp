#include "platoon_lua.h"
#include "../platoonquerylua_fixture.h"

namespace platoonqueries {
using bvser32::Word;
struct Original : platoonlua32::World<> {
    U item[0x64/4]{},base[0xe0/4]{};
    Original() : World(init) {
        Call(0x4fb060,{},{P(base)});
        scripttask32::Attach(vm,P(base),"base");
        Word(P(base)+0x4c+24)=Word(P(item)+8+24)=15;
        p[0].At(0xf8)=P(item);
    }
    ~Original() {
        self.At(0x3c)=p[0].At(0xf8)=p[0].At(0xfc)=0;
        Call(0x4034a0,{0,P(item)+8});
        Call(0x4034a0,{0,P(base)+0x4c});
        Call(0x4fb400,{},{P(base)});
    }
    void Trial(U i) {
        world.sim.option.enabled=i%3!=1;
        Word(side+0x190)=U(Faction(i));
        self.At(0x3c)=i%4 ? units[1].Entity():0;
        p[0].At(0xfc)=i%7 ? P(base):0;
        platoon32::Assign(P(base)+0x4c,Name(i));
        platoon32::Assign(P(item)+8,Name(i+1));
        platoon32::Assign(P(&self)+0x40,Name(i+2));
        Run("sample("+std::to_string(i)+")");
        std::printf("[%s] %s\n",platoon32::Text(p[0].Obj()+0x84),Result().c_str());
    }
};
} // namespace platoonqueries
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    platoonlua32::Prepare({0x107eda0,0x107edb0,0x107edc0,0x107edd0,0x107ede0,0x107edf0,0x107ee00,0x107ee10,0x107ee20,0x107ee30,0x107ee40});
    return platoonqueries::Cases<platoonqueries::Original>(argc,argv);
}
