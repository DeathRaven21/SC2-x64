#include "ai_brain_lua.h"
#include "spatial_entities.h"
#include "unit_runtime.h"
#include "../simrect_fixture.h"

namespace simrect {
using bvser32::Word;
struct Original {
    script32::State vm;
    alignas(8) U data[0xb70/4]{},sim=P(data);
    spatial32::Space space{64,64};
    unit32::Entity others[count];
    unit32::Unit units[count];
    U items[count]{};
    Original() {
        U first=Word(0x152933c);
        for (U f:{0x10801e0,0x10801f0,0x1080200,0x1080310}) Call(f);
        for (U p=Word(0x152933c);p!=first;p=Word(p+16)) {
            std::printf("%s [%s] [%s]\n",reinterpret_cast<const char*>(Word(p+4)),
                reinterpret_cast<const char*>(Word(p+8)),reinterpret_cast<const char*>(Word(p+12)));
            Call(Word(Word(p)),{0,p},{P(vm.wrapper)});
        }
        Word(sim)=0x1381b24;
        Word(sim+0x8dc)=P(vm.wrapper);
        Word(Word(vm.Get())+0x22c)=sim;
        Word(sim+0x928)=P(&space);
        blueprint32::Run(vm,Init());
        for (U i=0;i<count;++i) {
            U e=items[i]=IsUnit(i) ? units[i].Entity():others[i].Obj();
            Call(0x4fb060,{},{e});
            unit32::SetupEntity(e,IsUnit(i));
            scripttask32::Attach(vm,e,Name(i).c_str());
            space.Add(e,Layer(i));
        }
    }
    ~Original() {
        for (U e:items) {
            space.Remove(e);
            Call(0x4fb400,{},{e});
        }
        Word(Word(vm.Get())+0x22c)=0;
    }
    void Update(U i,Point position,Box box) { space.Update(items[i],&position,&box); }
    std::string Run(const char* text) {
        blueprint32::Run(vm,text);
        return blueprint32::Result(vm);
    }
};
} // namespace simrect

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    unit32::RegisterUnits(false);
    spatial32::Prepare();
    return simrect::Cases<simrect::Original>(argc,argv);
}
