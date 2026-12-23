#include "frontend_scene.h"
#include "world_view.h"
#include "../constructradial_fixture.h"

namespace worldselect {
using frontend32::Byte;
constexpr U panel=0x18f37f8;
static char* Path(U p) { return reinterpret_cast<char*>(p+0x140); }
extern "C" __attribute__((used)) void __cdecl SetRadialTexture(U item,const char* path) {
    std::snprintf(Path(item),128,"%s",path?path:"");
}
static __attribute__((naked)) void Image() {
    asm volatile("pushl 4(%esp);pushl %edi;call _SetRadialTexture;addl $8,%esp;ret $4");
}
static void __stdcall SetLabel(U p,const stats32::Text* text,U,U) {
    std::snprintf(Path(p),128,"%s",text->c_str());
}
static void __stdcall QueueUpdate(U) { Queue(); }
static void __stdcall TipUpdate(U) { Tooltip(); }
static void State() { ++refresh; }
static void Observe() {
    HookJump(0xb1b3d0,reinterpret_cast<void*>(SetLabel));
    HookJump(0xb17f00,reinterpret_cast<void*>(Image));
    HookJump(0xb10000,reinterpret_cast<void*>(State));
    HookJump(0xbd6c40,reinterpret_cast<void*>(QueueUpdate));
    HookJump(0xbd8490,reinterpret_cast<void*>(TipUpdate));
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
    U records[16]{};
    Begin(n);
    frontend32::Scene scene;
    frontend32::Control controls[Count];
    scene.Reset(false,true);
    U markers[3]{},buttons[3]{},children[3]{};
    auto range=[](frontend32::Control& item,U* list,U count) {
        item.data[10]=P(list);
        item.data[11]=P(list+count);
    };
    for (U i=0;i<Count;++i) {
        auto& c=controls[i];
        c.Init(labels[i]);
        c.Flag(0x78)=(n+i)%2;
        c.Flag(0x9d)=n%2;
        c.data[0x98/4]=(n+i)%3;
        if (Attached(n,i)) scene.Add(c);
    }
    for (U i=0;i<3;++i) {
        markers[i]=controls[Marker+i].Address();
        buttons[i]=controls[Button+i].Address();
        children[i]=controls[Child+i].Address();
        range(controls[Marker+i],children+i,1);
    }
    range(controls[Indicators],markers,3);
    range(controls[Buttons],buttons,3);
    Call(0xbd0220);
    Word(panel)=scene.Address();
    Byte(panel+5)=0;
    Word(panel+0x1c)=0;
    std::strcpy(reinterpret_cast<char*>(panel+0x94),"wheel");
    Word(panel+0xa4)=5;
    if (OtherArmy(n)) Word(driver.view.Address()+0x4c0)=~0u;
    U bp=Word(obj+0x1ac);
    U army=P(driver.view.army);
    Word(obj+0x5c0)=bp;
    SetCategory(army+0x1b8,rules,Allowed(n));
    SetCategory(obj+0x5c8,rules,0);
    Category(bp+0x578).Reset();
    SetCategory(bp+0x578,rules,65535);
    for (U i=0;i<16;++i) {
        U record=Call(0x5b6f60,{0,rules},{i});
        records[i]=record;
        Word(record+0x66c)=Icon(n,i);
        Word(record+0x670)=Page(n,i);
    }
    U upgrades[2][8]{};
    unsigned length=n%4 ? 2 : 0;
    for (U i=0;i<length;++i) {
        const char* key=i && n%5 ? "MoDuLe" : "other";
        upgrades[i][0]=(n>>2)&1;
        std::strcpy(reinterpret_cast<char*>(upgrades[i]+2),key);
        upgrades[i][6]=std::strlen(key);
        upgrades[i][7]=15;
    }
    Word(obj+0x530)=P(upgrades);
    Word(obj+0x534)=P(upgrades+length);
    auto report=[&](bool filled) {
        Report(filled,Byte(panel+5),Word(panel+0x1c),Word(panel+0x14)==obj+8);
        for (U i=0;i<8;++i) {
            U p=controls[i].data[0x50/4],code=0;
            for (U j=0;j<16;++j) if (records[j]==p) code=j+1;
            if (p && !code) std::abort();
            Choice(code,Path(controls[i].Address()));
        }
        for (U i=Name;i<Info;++i) Caption(Path(controls[i].Address()));
        for (U i=Info;i<Count;++i) {
            auto& c=controls[i];
            Flag(c.Flag(0x78),c.Flag(0x9d),c.data[0x98/4]);
        }
        End();
    };
    auto filled=Call(0xbd1ab0,{0,n%23==7?0:obj},{panel,Initial(n)})&255;
    report(filled);
    if (n%9!=1) {
        if (n%2) Call(0xbd2980,{obj,panel});
        else Call(0xbd2970,{obj});
        report(false);
        if (n%2) {
            U pair[3]{},event[16]{16};
            Call(0x9c5d70,{0,0,0,0,P(pair)},{panel+8,obj});
            event[0x38/4]=5;
            if (!(Call(0xbda810,{},{0,P(event),0,0,0,0,0,0,15})&255)) std::abort();
        } else Call(0xbd2470,{},{panel,1,obj});
        report(false);
    }
    Category(obj+0x5c8).Reset();
    Category(army+0x1b8).Reset();
    Call(0xbd0350);
    std::puts("");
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
