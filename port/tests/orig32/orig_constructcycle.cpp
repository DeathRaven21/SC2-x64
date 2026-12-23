#include "frontend_scene.h"
#include "world_view.h"
#include "../constructcycle_fixture.h"

namespace worldselect {
using frontend32::Byte;
using frontend32::Check;
constexpr U panel=0x18f37f8;
static char* Path(U p) { return reinterpret_cast<char*>(p+0x140); }
extern "C" __attribute__((used)) void __cdecl SetWheelTexture(U item,const char* path) {
    std::snprintf(Path(item),128,"%s",path?path:"");
}
static __attribute__((naked)) void Image() {
    asm volatile("pushl 4(%esp);pushl %edi;call _SetWheelTexture;addl $8,%esp;ret $4");
}
static U OnlyId(U group) {
    Check(Word(group+8)==1);
    U node=Word(Word(group+4));
    return Word(Word(node+16)+0x1a0);
}
static float __thiscall Distance(U) { return 32.75f; }
static void __thiscall FocusSelection(U,U group,U track,float distance,float time) {
    Focus(OnlyId(group),bool(track&255),distance,time);
}
static void __stdcall OnSelect(U,U group,U end) { SelectOne(OnlyId(group),bool(end)); }
static void __stdcall OnPresent(U target) { PresentOne(Word(target+0x1a8)); }

struct Lens {
    U raw[0x620/4]{},slots[21]{},camera=P(raw),registry=Call(0x9c12a0);
    Lens() {
        raw[0]=P(slots);
        slots[1]=Word(0x1393e24+4); // CameraImpl::Name
        slots[0x34/4]=P(reinterpret_cast<void*>(FocusSelection));
        slots[0x50/4]=P(reinterpret_cast<void*>(Distance));
        std::strcpy(reinterpret_cast<char*>(camera+0x5cc),"WorldCamera");
        Word(camera+0x5dc)=11;
        Word(camera+0x5e0)=15;
        Word(registry+4)=P(&camera);
        Word(registry+8)=Word(registry+12)=P(&camera+1);
    }
    ~Lens() { Word(registry+4)=Word(registry+8)=Word(registry+12)=0; }
};

static void Case(Data& grid,U rules,U n) {
    WheelPlan plan{n};
    Original driver(grid,rules);
    driver.Apply(plan.Setup());
    U view=driver.view.Address(),tree=view+0x68;
    Word(view+0x4c0)=plan.Away()?~0u:0u;
    Check(Call(0x532a30,{},{tree})==tree);
    std::vector<orders32::Unit> units(plan.Count()+1);
    std::vector<U> entries(plan.Count()*2);
    for (U i=0;i<units.size();++i) {
        auto& unit=units[i];
        unit.Init(plan.Id(i));
        U u=unit.Address(),bp=Call(0x5b6f60,{0,rules},{plan.Ordinal(i)});
        Word(u+0xc)=view;
        Word(u+0x180)=plan.Rival(i)?0:P(driver.view.army);
        Word(u+0x1ac)=Word(u+0x5c0)=bp;
        Byte(u+0x292)=plan.Busy(i);
        Word(u+0x680)=driver.q[plan.Queued(i)].Address();
        if (i<plan.Count()) Call(0x532710,{P(&entries[2*i])},{tree,u,0x100});
    }

    Byte(0x18ca540)=plan.Pad();
    Call(0xbd0220);
    std::strcpy(reinterpret_cast<char*>(panel+0x94),"wheel");
    Word(panel+0xa4)=5;
    U pair[3]{};
    Call(0x9c5d70,{0,0,0,0,P(pair)},{panel+8,units[plan.Anchor()].Address()});
    if (plan.Hover()) Word(view+0x51c)=units[(plan.Anchor()+1)%units.size()].Address()+8;
    frontend32::Control controls[5][5];
    U child[5][2]{};
    for (U i=0;i<5;++i) {
        auto* c=controls[i];
        for (U j=0;j<5;++j) c[j].Flag(0x78)=(n+i+j)%2;
        std::strcpy(Path(c[0].Address()),"seed");
        for (U j=0;j<2;++j) {
            child[i][j]=c[2*j+1].Address();
            c[2*j].data[10]=P(&child[i][j]);
            c[2*j].data[11]=P(&child[i][j]+1);
            Word(panel+0x2c+16*i+4*j)=c[2*j].Address();
        }
        Word(panel+0x34+16*i)=c[4].Address();
        c[4].data[0x80/4]=Opacity(.625f);
    }
    U order[104]{};
    Check(Call(0xbd82c0,{},{panel,P(order)})==P(order));
    std::printf("%u %u %u",n,(order[1]-order[0])/4,(order[2]-order[0])/4);
    for (U p=order[0];p!=order[1];p+=4) std::printf(" %u",Word(Word(p)+0x1a8));
    Call(0xbdce50,{},{P(order)});
    Call(0xbd8490,{},{panel});
    for (auto& c:controls)
        DrawSlot(c[0].Flag(0x78),c[1].Flag(0x78),c[2].Flag(0x78),c[3].Flag(0x78),
                 c[4].data[0x80/4],Path(c[0].Address()));
    if (n%3) {
        U event[16]{16};
        event[0x38/4]=plan.Previous()?6:7;
        Check(!(Call(0xbda810,{},{0,P(event),0,0,0,0,0,0,15})&255));
    } else Call(0xbd9370,{},{plan.Previous()});
    std::puts("");

    Word(view+0x51c)=0;
    Call(0xbd0350);
    Byte(0x18ca540)=0;
    for (U i=0;i<plan.Count();++i) Call(0x5328a0,{P(&entries[2*i])});
    Call(0x532ae0,{},{tree});
}
} // namespace worldselect

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    script32::Runtime runtime;
    std::uint32_t originalName[2]{};
    std::memcpy(originalName,reinterpret_cast<void*>(0xefdd2e),sizeof originalName);
    taskcounts32::Prepare();
    bind32::Entities();
    bind32::Install({});
    Call(0x106a160);
    bind32::CategoryBindings();
    cmd32::RegisterCommand();
    orders32::RegisterUserUnit(true);
    Call(0xb661b0);
    clients::Init();
    Call(0x1066560);
    Call(0x108b260);
    {
        bind32::EntitiesSession catalog(worldselect::BarRecords().c_str());
        catalog.Publish();
        std::memcpy(reinterpret_cast<void*>(0xefdd2e),originalName,sizeof originalName);
        HookJump(0xb17f00,reinterpret_cast<void*>(worldselect::Image));
        HookJump(0xa8c3f0,reinterpret_cast<void*>(worldselect::OnSelect));
        HookJump(0xbd1840,reinterpret_cast<void*>(worldselect::OnPresent));
        worldselect::Lens camera;
        worldselect::Data grid;
        int n=argc>1?std::atoi(argv[1]):512;
        for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules,i);
    }
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
