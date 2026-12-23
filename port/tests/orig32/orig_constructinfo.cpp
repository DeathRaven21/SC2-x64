#include "frontend_scene.h"
#include "world_view.h"
#include "../constructinfo_fixture.h"

namespace worldselect {
using frontend32::Byte;
using frontend32::Check;
constexpr U panel=0x18f37f8;
static char* Value(U p) { return reinterpret_cast<char*>(p+0x140); }
static void __stdcall SetLabel(U p,const stats32::Text* text,U,U) {
    std::snprintf(Value(p),96,"%s",text->c_str());
}
static U __fastcall Color(const char* name) { return Warning(name); }
static void __attribute__((naked)) Localize() {
    asm("pushl %esi; movl %esi,%eax; movl 8(%esp),%ecx; movl $15,24(%eax);"
        "1: movb (%ecx),%dl; movb %dl,4(%esi); incl %ecx; incl %esi;"
        "testb %dl,%dl; jnz 1b; subl %eax,%esi; decl %esi; movl %esi,20(%eax); popl %esi; ret");
}
static U NoLua() { return 0; }

static void Observe() {
    using bind32::Field;
    auto* weapon=reinterpret_cast<reftest::Type*>(weapon32::Lookup(weapon32::Descriptor));
    auto* unit=reinterpret_cast<reftest::Type*>(bind32::Lookup(0x1539c60));
    auto field=[&](const char* group,const char* key) {
        auto& entry=Field(unit,group);
        return entry.offset+Field(entry.type,key).offset;
    };
    Check(Field(weapon,"Damage").offset==0xb0 && Field(weapon,"InitiallyDisabled").offset==0x12d);
    Check(Field(weapon,"MaxRadius").offset==0xdc);
    Check(field("Defense","MaxHealth")==0x40c && field("Physics","MaxSpeed")==0x760);
    HookJump(0xb1b3d0,reinterpret_cast<void*>(SetLabel));
    HookJump(0xb27c40,reinterpret_cast<void*>(Color));
    HookJump(0xac1100,reinterpret_cast<void*>(NoLua));
    HookJump(0x4a1800,reinterpret_cast<void*>(Localize));
}
static void Text(U where,const char* s) {
    Call(0x4034a0,{0,where});
    Call(0x4058a0,{0,where},{P(s)});
}
static void Case(Data& grid,U rules,U n) {
    InfoPlan p(n);
    Original driver(grid,rules);
    driver.Apply(p.plan);
    U owner=Word(driver.units[0].Address()+0x1ac);
    U product=Call(0x5b6f60,{0,rules},{p.target});
    auto& exclude=*reinterpret_cast<category32::Category*>(owner+0x3a8);
    exclude.Reset(); exclude.Init(); exclude.helper=rules;
    if (p.skip) exclude.Add(p.target);
    Text(product+0x480,"Research kit");
    Text(product+0x24,"Upgrade");
    Word(product+0x520)=BitsOf(p.costEnergy);
    Word(product+0x524)=BitsOf(p.costMass);
    Word(product+0x504)=BitsOf(p.time);
    U unit=driver.units[0].Address();
    Word(unit+0x180)=P(driver.view.army);
    Word(unit+0x5c0)=owner;
    Word(unit+0x5c0+0x68)=BitsOf(p.rate);
    Word(unit+0x5c0+0x84)=BitsOf(p.energy);
    Word(unit+0x5c0+0x88)=BitsOf(p.mass);
    Word(unit+0x5c0+0x8c)=BitsOf(p.duration);
    if (!p.Focus()) Word(driver.view.Address()+0x4c0)=~0u;
    driver.view.army[0x98/4]=BitsOf(p.supplyEnergy);
    driver.view.army[0x9c/4]=BitsOf(p.supplyMass);
    Word(product+0x40c)=BitsOf(p.Health());
    Word(product+0x760)=BitsOf(p.Speed());
    U weapons[5][0x140/4]{},items[5]{},saved[3]{};
    for (U i=0;i<p.Count();++i) {
        items[i]=P(weapons[i]);
        Byte(items[i]+0x12d)=p.Disabled(i);
        Word(items[i]+0xb0)=BitsOf(p.Damage(i));
        Word(items[i]+0xdc)=BitsOf(p.Range(i));
    }
    std::memcpy(saved,reinterpret_cast<void*>(product+0x8e4),sizeof saved);
    Word(product+0x8e4)=P(items);
    Word(product+0x8e8)=Word(product+0x8ec)=P(items+p.Count());

    frontend32::Scene scene;
    frontend32::Control controls[std::size(infoNames)];
    scene.Reset(true,true);
    Byte(0x18ca540)=1;
    Call(0xbd0220);
    Word(panel)=scene.Address();
    if (p.Current()) {
        U pair[3]{};
        Call(0x9c5d70,{0,0,0,0,P(pair)},{panel+8,unit});
    }
    for (U i=0;i<std::size(infoNames);++i) {
        auto& c=controls[i];
        c.Init(infoNames[i]);
        c.data[0xe8/4]=0x101+i;
        if (i<8 && p.Filled()) c.data[0x50/4]=product;
        if (p.Present(i)) scene.Add(c);
    }
    std::printf("%u ",n);
    auto report=[&](U fn) {
        U result=Call(fn,{},{controls[p.Slot()].Address(),0,0,0,0,0,0,0,15});
        InfoState(result&255,Word(panel+0x88)==product,controls[10].Flag(0x78));
        for (U i=8;i<std::size(infoNames);++i) InfoLabel(Value(controls[i].Address()),controls[i].data[0xe8/4]);
    };
    report(0xbdae30);
    report(0xbdb3c0);
    std::puts("");
    std::memcpy(reinterpret_cast<void*>(product+0x8e4),saved,sizeof saved);
    Call(0xbd0350);
    Byte(0x18ca540)=0;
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
