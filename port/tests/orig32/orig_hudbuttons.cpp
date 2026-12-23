#include "world_view.h"
#include "../hudbuttons_fixture.h"

namespace worldselect {
static ButtonTrial trial{};
static void __stdcall Menu(U show) { EventMark('M',show); }
static U __cdecl Session() { EventMark('S');return trial.Session(); }
static U __cdecl Campaign() { return trial.Session()==2; }
static void __cdecl Scoreboard() { EventMark('B'); }
static void __stdcall Objectives(U show) {
    *reinterpret_cast<unsigned char*>(0x18f4250)=show;
    EventMark('O',show);
}
static U __stdcall Station(U selected) {
    EventMark('R',selected);
    return trial.Station(selected!=0);
}
static void __cdecl Research() { EventMark('T'); }
static void __stdcall Present(U unit) { if (unit) std::abort();EventMark('P'); }
template<class F> static void Hook(U addr,F fn) { HookJump(addr,reinterpret_cast<void*>(fn)); }
static void Prepare() {
    Hook(0xbe1d00,Menu);Hook(0xc4b130,Session);Hook(0xad8390,Campaign);
    Hook(0xc0a8f0,Scoreboard);Hook(0xbed5a0,Objectives);
    Hook(0xbfab80,Station);Hook(0xbfaeb0,Research);Hook(0xbd1840,Present);
}
static void Case(Data& grid,U rules,U n) {
    trial={n};
    SelectionCase plan(n);
    orders32::Unit units[25];
    Original driver(grid,rules);
    Word(driver.view.Address()+0x4c0)=plan.focus;
    *reinterpret_cast<unsigned char*>(0x18ca540)=1;
    for (U i=0;i<=plan.count;++i) {
        auto& entity=units[i];
        entity.Init(i+12);
        U ordinal=i==plan.count?(n/5)%10:plan.ordinal[i];
        U bp=Call(0x5b6f60,{0,rules},{ordinal});
        entity.data[0xc/4]=driver.view.Address();
        entity.data[0x180/4]=P(driver.view.army);
        entity.data[0x1ac/4]=bp;
        entity.data[0x5c0/4]=bp;
        if (i==plan.count) break;
        U pair[3]{};
        Call(0x9c5d70,{0,0,0,0,P(pair)},{driver.Selection(),entity.Address()});
    }
    auto* cursor=units+plan.count;
    Word(driver.view.Address()+0x51c)=n%7?cursor->Address()+8:0;
    Call(0xbd0220);
    U event[24]{};
    event[0]=trial.Type();
    event[0x38/4]=trial.Button();
    *reinterpret_cast<unsigned char*>(0x18f3b25)=trial.Blocked();
    *reinterpret_cast<unsigned char*>(0x18f4250)=trial.Open();
    std::printf("%u",n);
    bool consumed=Call(0xbe0ce0,{0,0x18f3aa8},{P(event)})&255;
    Result(consumed,*reinterpret_cast<unsigned char*>(0x18f4250));
    Word(driver.view.Address()+0x51c)=0;
    Call(0xbd0350);
    *reinterpret_cast<unsigned char*>(0x18ca540)=0;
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
        worldselect::Prepare();
        worldselect::Data grid;
        int n=argc>1?std::atoi(argv[1]):512;
        for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules,i);
    }
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
