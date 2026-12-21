#include "world_view.h"
#include "../cargobar_fixture.h"

namespace worldselect {
// Real engine category and command queue lookups. Observe the output at
// the PC scene boundary, without creating a window or a graphics device.
struct Control {
    U words[0x180/4]{};
    char text[96]{};
    U Value() const { return words[0x50/4]; }
    bool Visible() const { return (words[0x78/4]&255)!=0; }
};
static Control slots[10],units[10],arrows[2],boxes[10],numbers[10];
static Control* __stdcall Find(U,const char* name) {
    unsigned k=0;
    if (std::sscanf(name,"buildbar_slot%u",&k)==1) {
        if (std::strstr(name,"_unit")) return units+(k-1);
        auto* p=slots+k-1;
        p->words[0x48/4]=P(p);
        p->words[0x5c/4]=k-1;
        return p;
    }
    if (std::sscanf(name,"addon_checkbox_%u",&k)==1) return boxes+(k-1);
    if (std::sscanf(name,"selectbar_countslot%u",&k)==1) return numbers+(k-1);
    if (!std::strcmp(name,"buildbar_leftarrow")) return arrows;
    if (!std::strcmp(name,"buildbar_rightarrow")) return arrows+1;
    return nullptr;
}
static void __stdcall SetText(Control* control,U value,U,U) {
    std::snprintf(control->text,sizeof(control->text),"%s",reinterpret_cast<char*>(value+4));
}
static void __attribute__((naked)) SetImage() {
    asm("movl 4(%esp), %eax; testl %eax,%eax; jz 2f; leal 384(%edi), %ecx; 1: movb (%eax), %dl;"
        "incl %eax; movb %dl, (%ecx); incl %ecx; testb %dl, %dl; jnz 1b; 2: ret $4");
}
static void __attribute__((naked)) SetBackground() {
    asm("movl %edx,380(%esi); ret $12");
}
static void StateChange() {}
static void Observe() {
    HookJump(0xb102c0,reinterpret_cast<void*>(&SetBackground));
    HookJump(0xb10000,reinterpret_cast<void*>(&StateChange));
    HookJump(0xb20fc0,reinterpret_cast<void*>(&Find));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(&SetText));
    HookJump(0xb17f00,reinterpret_cast<void*>(&SetImage));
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
static void Case(Data& grid,U rules,U n,script32::State& ui) {
    Manifest m(n);
    Original driver(grid,rules);
    auto plan=Tray(n);
    plan.units[0].category=m.carrier;
    driver.Apply(plan);
    U obj=driver.units[0].Address();
    Word(obj+0x180)=P(driver.view.army);
    U panel=0x18f37f8,view=driver.view.Address(),cargo=view+0xfc;
    Word(panel)=1;
    std::memcpy(reinterpret_cast<void*>(panel+8),reinterpret_cast<void*>(driver.Selection()),12);
    Word(panel+0xa8)=15;
    std::strcpy(reinterpret_cast<char*>(panel+0x94),"pc_units");
    Word(panel+0xa4)=8;
    Word(panel+0x78)=6;
    Word(0x18f3818)=m.offset;
    Word(view+0x28)=P(ui.wrapper);
    Word(0x18ca5d0)=P(driver.controller);
    driver.controller[0x30/4]=P(ui.wrapper);
    if (ui.Run("result=''")) std::abort();
    U head[16]{};
    head[0]=head[1]=head[2]=P(head);
    head[0x38/4]=0x101;
    Word(0x18f3878)=P(head);
    Word(0x18f387c)=0;
    U army=P(driver.view.army),bp=Word(obj+0x1ac);
    Word(obj+0x5c0)=bp;
    SetCategory(army+0x1b8,rules,65535);
    SetCategory(obj+0x5c8,rules,0);
    Category(bp+0x578).Reset();
    SetCategory(bp+0x578,rules,65535);
    for (U i=0;i<16;++i) {
        U record=Call(0x5b6f60,{0,rules},{i});
        Word(record+0x7b4)=Motion(n,i);
        Word(record+0x7ac)=Layer(n,i);
    }
    unitmap32::DB<Manifest::capacity> map;
    orders32::Unit passengers[Manifest::capacity];
    Call(0x9c5d40,{0,0,0,0,cargo});
    for (U i=0;i<Manifest::capacity;++i) {
        auto& p=passengers[i];
        p.Init(100+i);
        U a=p.Address();
        Word(a+0xc)=view;
        Word(a+0x1ac)=Call(0x5b6f60,{0,rules},{m.type[i]});
        Word(a+0x15c)=((m.dead>>i&1)<<8)|(m.building>>i&1);
        map.nodes[i].key=100+i;
        map.nodes[i].value=a;
        if (m.selected>>i&1) {
            U out[3]{};
            Call(0x9c5d70,{0,0,0,0,P(out)},{cargo,a});
        }
    }
    Word(view+0x60)=P(map.head);
    Word(view+0x64)=map.size;
    Word(obj+0xb8)=P(m.id);
    Word(obj+0xbc)=P(m.id+m.size);
    std::printf("%u ",n);
    Call(0xbd2a90,{},{obj});
    for (U step=0;step<3;++step) {
        unsigned size=0;
        for (U i=0;i<10;++i) if (slots[i].Visible()) {
            auto* path=reinterpret_cast<char*>(slots[i].words[0x17c/4]);
            std::printf("%s:%s:%s%c ",units[i].text,std::strrchr(path,'/')+1,
                        numbers[i].text,boxes[i].Visible()?'*':'-');
            ++size;
        }
        U bits=0;
        for (U i=0;i<Manifest::capacity;++i) {
            U out[2]{};
            Call(0xa8fe30,{passengers[i].Address(),0,0,0,0,P(out)},{cargo});
            if (out[1]!=Word(cargo+4)) bits|=1u<<i;
        }
        std::printf("%x|",bits);
        if (!size || step==2) break;
        Call(0xbd5570,{},{slots[n%size].Value()});
    }
    if (ui.Top()) std::abort();
    Call(0x46f8c0,{},{ui.Get(),P("result")});
    std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{ui.Get(),U(-1)})));
    Call(0x426690,{},{ui.Get(),1});
    Call(0xbdd020,{0,0x18f3874},{head[1]});
    Word(0x18f3878)=Word(0x18f387c)=0;
    Call(0x9c2560,{cargo});
    Call(0xab4ff0,{0x18f380c,0});
    Category(obj+0x5c8).Reset();
    Category(army+0x1b8).Reset();
    Word(0x18ca5d0)=0;
    std::memset(reinterpret_cast<void*>(panel+8),0,12);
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
        script32::State ui;
        if (ui.Run(worldselect::cargoScript)) return 3;
        worldselect::Data grid;
        int n=argc>1?std::atoi(argv[1]):512;
        for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules,i,ui);
    }
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
