#include "ai_brain_lua.h"
#include "army_console.h"
#include "statvalues.h"
#include "spatial_entities.h"
#include "unit_runtime.h"
#include "../simrect_fixture.h"
#include <algorithm>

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
        for (U f:{0x10801e0,0x10801f0,0x1080200,0x1080310,0x1080540,0x1080550,0x1080560,0x10806c0,
                  0x10806d0,0x10806e0}) Call(f);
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
        armyconsole32::FreeCanvas(sim);
        Word(Word(vm.Get())+0x22c)=0;
    }
    void Update(U i,Point position,Box box) { space.Update(items[i],&position,&box); }
    void Flags(U j,bool dead,bool removed) {
        *reinterpret_cast<unsigned char*>(items[j]+0x185)=dead;
        *reinterpret_cast<unsigned char*>(items[j]+0x1a1)=removed;
    }
    void Sort(Point position,U budget) {
        U order[count];
        std::copy_n(items,count,order);
        Call(0x89b950,{},{P(order),P(order+count),budget,
            floats::Bits(position.x),floats::Bits(position.y),floats::Bits(position.z)});
        for (U e:order) std::printf("%c",int(65+(std::find(items,items+count,e)-items)));
    }
    void Draw() {
        U q=Word(sim+0x9bc);
        if (!q || Word(q+8)-Word(q+4)!=18*32) std::abort();
        for (U p=Word(q+4);p<Word(q+8);p+=32)
            floats::Print(*reinterpret_cast<U(*)[8]>(p));
        Word(q+8)=Word(q+4);
        std::puts("");
    }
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
    stats32::PrepareValues(true);
    Call(0x1065f10);
    Call(0xb661b0);
    int status=simrect::Cases<simrect::Original>(argc,argv);
    Call(0x109b920);
    return status;
}
