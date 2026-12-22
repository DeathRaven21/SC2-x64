#include "frontend_scene.h"
#include "script_state.h"
#include "../constructkeys_fixture.h"

namespace constructkeys {
using frontend32::Word;
constexpr U owner=0x18f37f8;
struct BP {
    U prefix[2]{};
    stats32::Text id{};
    BP() { id.capacity=15; }
    ~BP() { stats32::Take(id); }
    U Init(const char* name) {
        if (!name) return 0;
        stats32::Init(id,name);
        return P(prefix);
    }
};
static U builder;
static U __stdcall Current(U p) { Check(p==owner);return builder; }
static std::string texts[Count];
static void __stdcall Label(U p,const stats32::Text* value,U a,U b) {
    U i=Word(p+0x50);
    Check(i<Radio && !a && !b);
    texts[i]=value->c_str();
}
static void Case(Trial t) {
    script32::State vm,ui;
    Check(!vm.Run(t.Init().c_str()) && !ui.Run(t.Init().c_str()));
    U client[16]{},unit[0x1b0/4]{},descendants[Count]{};
    frontend32::Scene panel,hud;
    frontend32::Control elements[Count],child[Count];
    BP choices[11];
    client[12]=P(vm.wrapper);
    Word(0x18ca5d0)=P(client);
    Word(0x18ca654)=P(t.Split()?ui.wrapper:vm.wrapper);
    builder=t.Builder()?P(unit):0;
    unit[0x1ac/4]=choices[10].Init("builder");
    panel.Reset(true,true);
    hud.Reset(true,true);
    for (U i=0;i<Count;++i) {
        auto& item=elements[i];
        item.Init(Key(i).c_str());
        item.Flag(0x78)=t.Shown(i);
        child[i].Flag(0x78)=!t.Shown(i);
        descendants[i]=child[i].Address();
        item.data[10]=P(descendants+i);
        item.data[11]=P(descendants+i+1);
        item.Flag(0x95)=t.Checked(i);
        item.data[0x50/4]=i>=Button && i<Background?choices[i-Button].Init(t.Unit(i-Button)):i;
        texts[i]="seed";
        if (t.Present(i)) (i==Background?hud:panel).Add(item);
    }
    Word(owner)=panel.Address();
    Word(0x18f3d98)=t.Hud()?hud.Address():0;
    std::printf("%u",t.n);
    Call(0xbd5860);
    for (U i=0;i<Count;++i)
        Report(elements[i].Flag(0x78),child[i].Flag(0x78),texts[i].c_str());
    std::puts("");
    Check(!vm.Top() && !ui.Top());
    Check(!vm.Run(t.Split()?"assert(trace=='mi',trace)":"assert(trace=='dmi',trace)"));
    Check(!ui.Run(t.Split()?"assert(trace=='d',trace)":"assert(trace=='',trace)"));
    Word(owner)=Word(0x18f3d98)=Word(0x18ca5d0)=Word(0x18ca654)=0;
}
} // namespace constructkeys
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    script32::Runtime runtime;
    frontend32::Prepare();
    HookJump(0xbd1740,reinterpret_cast<void*>(constructkeys::Current));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(constructkeys::Label));
    int count=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<count;++i) constructkeys::Case({unsigned(i)});
}
