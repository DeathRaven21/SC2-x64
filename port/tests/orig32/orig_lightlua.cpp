#include "ai_brain_lua.h"
#include "unit_runtime.h"
#include "../lightlua_fixture.h"

namespace lightlua {
using namespace aibrain32;
struct Original {
    script32::State vm;
    U data[0xb70/4]{};
    unit32::Unit unit;
    unit32::Entity entity,blips[3];
    U links[3]{};

    Original() {
        Call(0x9d3d90);
        Call(0xecd720,{},{vm.Get(),P(data)});
        Apply(vm);
        blueprint32::Run(vm,init);
        for (U e:{entity.Obj(),unit.Entity()}) {
            Call(0x4fb060,{},{e});
            unit32::SetupEntity(e,e==unit.Entity());
            scripttask32::Attach(vm,e,e==unit.Entity()?"unit":"entity");
        }
        Word(unit.Entity()+0x190)=12;
        Word(entity.Obj()+0x190)=19;
        for (U i=0;i<3;++i) {
            links[i]=blips[i].Obj();
            Word(links[i]+0x190)=23+i;
        }
    }
    ~Original() {
        for (auto k:{0xa88u,0xa98u})
            if (auto addr=data[k/4+1]) Call(0xbbc8a0,{},{addr});
        for (U e:{unit.Entity(),entity.Obj(),links[0],links[1],links[2]})
            if (Word(e+0x27c)) Call(0xbbc8a0,{},{Word(e+0x27c)});
        for (U e:{entity.Obj(),unit.Entity()}) Call(0x4fb400,{},{e});
        Call(0xecd720,{},{vm.Get(),0});
        Call(0x9d3e00);
    }
    void Play(const std::string& s,U n) {
        Word(unit.Obj()+0x990)=P(links);
        Word(unit.Obj()+0x994)=P(links+n);
        blueprint32::Run(vm,s);
        std::printf(" %s",Result(vm).c_str());
        for (auto k:{0xa88u,0xa98u}) {
            auto* v=data+k/4;
            DumpCount(v[2]-v[1]);
            Dump(reinterpret_cast<void*>(v[1]),(v[2]-v[1])/4);
            v[2]=v[1];
        }
        for (U e:{unit.Entity(),entity.Obj(),links[0],links[1],links[2]}) {
            U bytes=Word(e+0x280)-Word(e+0x27c);
            DumpCount(bytes);
            Dump(reinterpret_cast<void*>(Word(e+0x27c)),bytes/4);
            Word(e+0x280)=Word(e+0x27c);
        }
    }
};
void Setup() {
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    Call(0x1097ec0); // Vector3 ZERO
    Call(0x1097f20); // Vector3 UNIT_Y
    U stop=Word(0x152933c);
    Call(0x10779d0);
    Call(0x10779e0);
    Call(0x10779f0);
    Call(0x1077a00);
    for (auto f=Word(0x152933c);f!=stop;f=Word(f+16))
        std::printf("%s [%s] [%s]\n",reinterpret_cast<char*>(Word(f+4)),
                    reinterpret_cast<char*>(Word(f+8)),reinterpret_cast<char*>(Word(f+12)));
}
} // namespace lightlua

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    lightlua::Setup();
    return lightlua::Cases<lightlua::Original>(argc,argv);
}
