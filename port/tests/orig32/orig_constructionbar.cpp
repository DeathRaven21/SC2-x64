#include "world_view.h"
#include "../constructionbar_fixture.h"

namespace worldselect {
// Real engine category and command queue lookups. Observe the output at
// the PC scene boundary, without creating a window or a graphics device.
struct Control {
    U words[0x180/4]{};
    char text[96]{};
    U Value() const { return words[0x50/4]; }
    bool Visible() const { return (words[0x78/4]&255)!=0; }
};
static Control tabs[3],label[3],buttons[13],icons[13],numbers[13];
static Control slots[10],units[10],arrows[2],marks[10];
static bool building=false;
static Control* __stdcall Find(U,const char* name) {
    unsigned k=0;
    if (building) {
        if (std::sscanf(name,"buildbar_slot%u",&k)==1) {
            if (std::strstr(name,"_unit")) return units+(k-1);
            auto* p=slots+k-1;
            p->words[0x48/4]=P(p);
            p->words[0x5c/4]=k-1;
            return p;
        }
        if (std::sscanf(name,"addon_checkmark_%u",&k)==1) return marks+(k-1);
        if (!std::strcmp(name,"buildbar_leftarrow")) return arrows;
        if (!std::strcmp(name,"buildbar_rightarrow")) return arrows+1;
    }
    if (std::sscanf(name,"rb_tab_%u",&k)==1) return tabs+(k-1);
    if (std::sscanf(name,"label_tab_%u",&k)==1) return label+(k-1);
    if (std::sscanf(name,"buildqueue_%u",&k)==1) return buttons+(k-1);
    if (std::sscanf(name,"buildqueue_uniticon%u",&k)==1) return icons+(k-1);
    if (std::sscanf(name,"buildqueue_count%u",&k)==1) return numbers+(k-1);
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
static void __attribute__((naked)) Lookup() {
    // Return the literal construction_menu key in an inline string.
    asm("movl 4(%esp), %eax; movl $15,24(%eax); xorl %ecx,%ecx;"
        "1: movb (%edi,%ecx),%dl; movb %dl,4(%eax,%ecx); testb %dl,%dl;"
        "jz 2f; incl %ecx; jmp 1b; 2: movl %ecx,20(%eax); ret $4");
}
static void __attribute__((naked)) Localize() {
    asm("pushl %esi; movl %esi,%eax; movl 8(%esp),%ecx; movl $15,24(%eax);"
        "1: movb (%ecx),%dl; movb %dl,4(%esi); incl %ecx; incl %esi;"
        "testb %dl,%dl; jnz 1b; subl %eax,%esi; decl %esi; movl %esi,20(%eax); popl %esi; ret");
}
static U NoLua() { return 0; }
static void __stdcall SkipTooltip(U) {}
static void Observe() {
    HookJump(0xb102c0,reinterpret_cast<void*>(&SetBackground));
    HookJump(0xb10000,reinterpret_cast<void*>(&StateChange));
    HookJump(0xb20fc0,reinterpret_cast<void*>(&Find));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(&SetText));
    HookJump(0xb17f00,reinterpret_cast<void*>(&SetImage));
    HookJump(0xb27a70,reinterpret_cast<void*>(&Lookup));
    HookJump(0xac1100,reinterpret_cast<void*>(&NoLua));
    HookJump(0x4a1800,reinterpret_cast<void*>(&Localize));
    HookJump(0xbd7ba0,reinterpret_cast<void*>(&SkipTooltip));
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
    U panel=0x18f37f8;
    Word(panel)=1;
    std::memcpy(reinterpret_cast<void*>(panel+8),reinterpret_cast<void*>(driver.Selection()),12);
    Word(panel+0xa8)=15;
    std::strcpy(reinterpret_cast<char*>(panel+0x94),"pc_units");
    Word(panel+0xa4)=8;
    Word(panel+0x78)=1;
    std::printf("%u ",n);
    Call(0xbd4770);
    for (U i=0;i<3;++i) if (tabs[i].Visible())
        std::printf("%u:%s ",tabs[i].Value(),label[i].text);
    auto& queue=n&1 ? driver.f[0] : driver.q[0];
    if (n&1) Word(obj+0x684)=queue.Address();
    for (U i=0;i<n%24;++i) {
        U constant[15]{i+100,~0u,0x3f800000};
        constant[7]=Call(0x5b6f60,{0,rules},{Product(n,i)});
        constant[14]=15;
        U command=driver.db.Create(P(constant),true,1);
        Call(0xaa7360,{},{command,2,Command(n,i)});
        Word(command+0x9c)=Number(n,i);
        Word(command+0xa0)=Price(n,i,0)?0x3f800000:0;
        Word(command+0xa4)=Price(n,i,1)?0x3f800000:0;
        queue.Add(command,3,~0u);
    }
    Call(0xbd6c40,{},{panel});
    for (U i=0;i<13;++i) if (buttons[i].Visible())
        std::printf("%s:%u:%s:%08x ",icons[i].text,icons[i].Value(),numbers[i].text,icons[i].words[0xc4/4]);
    U bp=Word(obj+0x1ac);
    U army=P(driver.view.army);
    Word(obj+0x5c0)=bp;
    SetCategory(army+0x1b8,rules,Allowed(n));
    SetCategory(obj+0x5c8,rules,0);
    Category(bp+0x578).Reset();
    SetCategory(bp+0x578,rules,65535);
    for (U i=0;i<16;++i) {
        U record=Call(0x5b6f60,{0,rules},{i});
        Word(record+0x674)=Priority(n,i);
        Word(record+0x7b4)=Motion(n,i);
        Word(record+0x7ac)=Layer(n,i);
    }
    // SSTIUnitVariableData keeps optional add-ons as bool/string pairs.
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
    for (auto& mark:marks) mark.text[0]=0;
    Word(0x18f3870)=(n/2)%6;
    Word(0x18f3818)=StripOffset(n);
    building=true;
    Call(0xbd2a90,{},{obj});
    building=false;
    std::printf("|%u%u ",(arrows[0].words[0x9c/4]>>8)&255,(arrows[1].words[0x9c/4]>>8)&255);
    for (U i=0;i<10;++i) if (slots[i].Visible()) {
        auto* path=reinterpret_cast<char*>(slots[i].words[0x17c/4]);
        char mark=std::strstr(marks[i].text,"gray")?'g':marks[i].text[0]?'y':'-';
        std::printf("%s:%s:%u%c ",units[i].text,std::strrchr(path,'/')+1,
                    (slots[i].words[0x9c/4]>>8)&255,mark);
        if (slots[i].Value()!=units[i].Value()) std::abort();
    }
    Call(0xab4ff0,{0x18f380c,0});
    Category(obj+0x5c8).Reset();
    Category(army+0x1b8).Reset();
    std::puts("");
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
        worldselect::Data grid;
        int n=argc>1?std::atoi(argv[1]):512;
        for (int i=0;i<n;++i) worldselect::Case(grid,catalog.rules,i);
    }
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
