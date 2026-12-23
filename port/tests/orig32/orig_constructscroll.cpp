#include "frontend_scene.h"
#include "world_view.h"
#include "../constructscroll_fixture.h"

namespace worldselect {
using frontend32::Byte;
constexpr U panel=0x18f37f8;
static char* Path(U p) { return reinterpret_cast<char*>(p+0x140); }
extern "C" __attribute__((used)) void __cdecl SetArrowTexture(U item,const char* path) {
    std::snprintf(Path(item),128,"%s",path?path:"");
}
static __attribute__((naked)) void Image() {
    asm volatile("pushl 4(%esp);pushl %edi;call _SetArrowTexture;addl $8,%esp;ret $4");
}
static void __stdcall Strip(U p) {
    if (p) Call(0xab4ff0,{panel+0x14,p});
    OnStrip(p?Word(p+0x1a8):0,Word(panel+0x20),Word(panel+0x78));
}
static void OnStart() { std::printf(" start"); }
static void Observe() {
    HookJump(0xbe0920,reinterpret_cast<void*>(OnStart));
    HookJump(0xb17f00,reinterpret_cast<void*>(Image));
    HookJump(0xbd2a90,reinterpret_cast<void*>(Strip));
    HookJump(0xbd5860,reinterpret_cast<void*>(OnKeys));
    Word(0x18ca66c)=Word(0x18ca770)=0;
}
static category32::Category& Category(U p) {
    return *reinterpret_cast<category32::Category*>(p);
}
static void SetCategory(U address,U rules,U mask) {
    auto& c=Category(address);
    c.Init();
    c.helper=rules;
    for (U i=0;i<16;++i) if ((mask>>i)&1) c.Add(i);
}
static void Case(Data& grid,U rules,U n) {
    Original driver(grid,rules);
    driver.Apply(Tray(n));
    U obj=driver.units[0].Address();
    Word(obj+0x180)=P(driver.view.army);
    frontend32::Scene scene;
    frontend32::Control items[6];
    scene.Reset(false,true);
    for (U i=0;i<6;++i) {
        items[i].Init(controls[i]);
        items[i].Flag(0x95)=(n>>i)&1;
        if (Present(n,i)) scene.Add(items[i]);
    }
    Call(0xbd0220);
    Word(panel)=scene.Address();
    Byte(panel+5)=0;
    Word(panel+0x20)=Offset(n);
    if (Selected(n)) {
        U pair[3]{};
        Call(0x9c5d70,{0,0,0,0,P(pair)},{panel+8,obj});
    }
    U bp=Word(obj+0x1ac);
    U army=P(driver.view.army);
    Word(obj+0x5c0)=bp;
    SetCategory(army+0x1b8,rules,Supply(n));
    SetCategory(obj+0x5c8,rules,0);
    Category(bp+0x578).Reset();
    SetCategory(bp+0x578,rules,65535);
    std::printf("%u %u",n,Call(0xbd42b0));
    U event[16]{n%2 ? 16u : 13u};
    auto dispatch=[&](U address,U button) {
        event[0x38/4]=button;
        U handled=Call(address,{},{items[0].Address(),P(event),0,0,0,0,0,0,15});
        std::printf(" h%u",handled&255);
    };
    dispatch(0xbda950,3);
    dispatch(0xbda810,3);
    dispatch(0xbda810,0);
    Call(0xbd4250);
    dispatch(0xbdb610,14);
    dispatch(0xbdb5a0,14);
    items[0].data[0x50/4]=n%7;
    if (n%5) dispatch(0xbdbf80,14);
    else Call(0xbd4610,{},{n%7});
    Call(0xbd4280);
    if (n&1) Call(0xbd2990,{},{obj});
    Report(Byte(panel+5),Word(panel+0x20),Word(panel+0x78),
           Path(items[3].Address()),Path(items[4].Address()),Path(items[5].Address()));
    Category(obj+0x5c8).Reset();
    Category(army+0x1b8).Reset();
    Call(0xbd0350);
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
        worldselect::Observe();
        worldselect::Data grid;
        int n=argc>1?std::atoi(argv[1]):512;
        for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules,i);
    }
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
