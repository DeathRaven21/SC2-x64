#include "world_view.h"
#include "../selectionbar_fixture.h"

namespace worldselect {
// Observe the packaged UI controls at the scene API. Player selection
// submission is captured before any driver, observer or Lua callbacks.
struct Control {
    U words[0x180/4]{};
    char text[96]{};
    bool Visible() const { return (words[0x78/4]&255)!=0; }
    bool Enabled() const { return (words[0x9c/4]&256)!=0; }
};
static Control scene,left,right,buttons[10],icons[10],numbers[10];
static U soundTable[8]{},selectionMask;
static char sound;
static Control* __stdcall Find(U,const char* name) {
    unsigned k=0;
    if (!std::strcmp(name,"selectbar_leftarrow")) return &left;
    if (!std::strcmp(name,"selectbar_rightarrow")) return &right;
    if (std::sscanf(name,"selectbar_slot%u",&k)==1) return buttons+(k-1);
    if (std::sscanf(name,"selectbar_unit%u",&k)==1) return icons+(k-1);
    if (std::sscanf(name,"selectbar_countslot%u",&k)==1) return numbers+(k-1);
    return nullptr;
}
static void __stdcall SetText(Control* control,U value,U,U) {
    std::snprintf(control->text,sizeof(control->text),"%s",reinterpret_cast<char*>(value+4));
}
static void __attribute__((naked)) SetImage() {
    asm("movl 4(%esp), %eax; leal 384(%edi), %ecx; 1: movb (%eax), %dl;"
        "incl %eax; movb %dl, (%ecx); incl %ecx; testb %dl, %dl; jnz 1b; ret $4");
}
static void __attribute__((naked)) SetBackground() {
    asm("movl %edx,380(%esi); ret $12");
}
static void StateChange() {}
static void __stdcall Submit(U,U set,U stop) {
    if (stop!=1) std::abort();
    U head=Word(set+4);
    selectionMask=0;
    for (U p=Word(head);p!=head;) {
        U unit=Word(p+16)-8;
        selectionMask|=1u<<Word(unit+0x1a8);
        Call(0x9cc9b0,{0,0,P(&p)});
    }
}
static void __thiscall Sound(void*,U* token) {
    sound=std::strstr(reinterpret_cast<char*>(token[1]),"deselection")?'-':'+';
}
static constexpr U panel=0x18f3e10;
static void Observe() {
    HookJump(0xb102c0,reinterpret_cast<void*>(&SetBackground));
    HookJump(0xb10000,reinterpret_cast<void*>(&StateChange));
    HookJump(0xb20fc0,reinterpret_cast<void*>(&Find));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(&SetText));
    HookJump(0xb17f00,reinterpret_cast<void*>(&SetImage));
    HookJump(0xa8c3f0,reinterpret_cast<void*>(&Submit));
    soundTable[7]=P(reinterpret_cast<void*>(&Sound));
    Word(0x18f0c20)=P(soundTable);
    Word(panel)=P(&scene);
    Call(0x9c5d40,{0,0,0,0,0x18f3800});
    for (U k=0;k<10;++k) {
        buttons[k].words[0x48/4]=P(&buttons[k]);
        buttons[k].words[0x5c/4]=k;
    }
}
static void Action(U address,U index,bool secondary=false) {
    U input[16]{5};
    input[6]=secondary ? 3 : 0;
    Call(address,{},{P(&buttons[index]),P(input),0,0,0,0,0,0,15});
}
static U Tooltip() {
    U unit=Word(panel+0x118);
    return unit ? Word(unit+0x1a8)+1 : 0;
}
static void Case(Data& grid,U rules,U n) {
    SelectionCase plan(n);
    orders32::Unit units[24];
    Original driver(grid,rules);
    Word(driver.view.Address()+0x4c0)=plan.focus;
    Word(panel+0x18)=0;
    for (U i=0;i<plan.count;++i) {
        auto& entity=units[i];
        entity.Init(i);
        U bp=Call(0x5b6f60,{0,rules},{plan.ordinal[i]});
        Word(bp+0x7b4)=Motion(n,plan.ordinal[i]);
        entity.data[0xc/4]=driver.view.Address();
        entity.data[0x180/4]=P(driver.view.army);
        entity.data[0x1ac/4]=bp;
        entity.data[0x5c0/4]=bp;
        U pair[3]{};
        Call(0x9c5d70,{0,0,0,0,P(pair)},{driver.Selection(),entity.Address()});
    }
    Call(0xbe5ae0,{},{panel,driver.Selection()});
    bool visible=(scene.words[0x24/4]&255)!=0;
    std::printf("%u %u ",n,visible);
    if (visible) {
        for (U j=0;j<plan.scroll && right.Visible();++j) Action(0xbe7960,0);
        for (U j=0;j<n%3 && left.Visible();++j) Action(0xbe7890,0);
        std::printf("%u:%d%d ",Word(panel+0x18),left.Visible(),right.Visible());
        for (U i=0;i<10;++i) if (buttons[i].Enabled()) {
            auto* path=reinterpret_cast<char*>(buttons[i].words[0x17c/4]);
            std::printf("%s:%s:%s ",std::strrchr(icons[i].text,'/')+1,numbers[i].text,
                        std::strrchr(path,'/')+1);
        }
        Action(0xbe7e70,plan.index);
        std::printf("%u ",Tooltip());
        Action(0xbe7f80,plan.index);
        selectionMask=~0u;
        sound='.';
        Action(0xbe7a70,plan.index,plan.right);
        std::printf("%u %c%08x",Tooltip(),sound,selectionMask);
    }
    std::puts("");
    U temp=0;
    Call(0xbe8220,{},{panel+8,P(&temp),Word(panel+0xc),Word(panel+0x10)});
    Word(panel+0x118)=0;
    Call(0x9c2560,{0x18f3800});
    Call(0x9c5d40,{0,0,0,0,0x18f3800});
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
    Call(0x9c2560,{0x18f3800});
    if (bvser32::Word(0x18f3e1c)) Call(0xbbc8a0,{},{bvser32::Word(0x18f3e1c)});
    entitytest::Shutdown();
    cmd32::ReleaseCommand();
    Call(0x10be800);
}
