#include "world_view.h"
#include "../hovercost_fixture.h"

namespace worldselect {
// Keep the real PC tooltip callbacks, client, selections, categories and
// command queues. A small retained scene captures the resulting labels.
struct Control {
    U a[0x160/4]{};
    char text[32]{};
    void Rect(U x,U y,U w,U h) {
        a[2]=x; a[3]=x+w; a[4]=y; a[5]=y+h;
    }
};
static const char* keys[]={"ttip_build_simple","ttip_bg","ttip_build_simple_title",
                           "ttip_build_simple_role","ttip_build_simple_mass",
                           "ttip_build_simple_energy","ttip_build_simple_time","ttip_label"};
static Control labels[9];
static Control* __stdcall Find(U,const char* key) {
    for (U i=0;i<8;++i) if (!std::strcmp(key,keys[i])) return labels+i;
    return labels+8;
}
static void __stdcall Assign(Control* control,U* str,U,U) {
    auto* s=str[6]<16?reinterpret_cast<const char*>(str+1):reinterpret_cast<const char*>(str[1]);
    std::snprintf(control->text,sizeof(control->text),"%s",s);
}
static U __cdecl Color() { return warning; }
static void __thiscall Place(Control* c,U x,U y,U x1,U y1,U) {
    c->Rect(x,y,x1-x,y1-y);
}
static void __thiscall ShowControl(Control* c,U value,U) { c->a[0x78/4]=value; }
static void __attribute__((naked)) Localize() {
    asm("pushl %esi; movl %esi,%eax; movl 8(%esp),%ecx; movl $15,24(%eax);"
        "1: movb (%ecx),%dl; movb %dl,4(%esi); incl %ecx; incl %esi;"
        "testb %dl,%dl; jnz 1b; subl %eax,%esi; decl %esi; movl %esi,20(%eax); popl %esi; ret");
}
static U NoLua() { return 0; }
static U __cdecl Registry() { return 1; }
static void __thiscall Register(void*,U entry) {
    if (entry!=0x18f37e8 || std::strcmp(reinterpret_cast<char*>(Word(entry+4)),"ui_showconstructionttip") ||
        *reinterpret_cast<char*>(Word(entry+8))) std::abort();
}
static int __cdecl AtExit(void*) { return 0; }
static void Observe() {
    HookJump(0x420030,reinterpret_cast<void*>(&Registry));
    HookJump(0x422320,reinterpret_cast<void*>(&Register));
    HookJump(0xefdfec,reinterpret_cast<void*>(&AtExit));
    Call(0x10907b0);
    if (Word(0x18f37f4)!=0x151deee || !(Word(0x151deee)&255)) std::abort();
    if (std::strcmp(reinterpret_cast<const char*>(0x13a94dc),"ShowToolTipCon") ||
        std::strcmp(reinterpret_cast<const char*>(0x13a94ec),"HideToolTipCon")) std::abort();
    HookJump(0xb20fc0,reinterpret_cast<void*>(&Find));
    HookJump(0xb1b3d0,reinterpret_cast<void*>(&Assign));
    HookJump(0xb27c40,reinterpret_cast<void*>(&Color));
    HookJump(0xb12080,reinterpret_cast<void*>(&Place));
    HookJump(0xb121c0,reinterpret_cast<void*>(&ShowControl));
    HookJump(0xac1100,reinterpret_cast<void*>(&NoLua));
    HookJump(0x4a1800,reinterpret_cast<void*>(&Localize));
}
static void Text(U where,const char* s) {
    Call(0x4034a0,{0,where});
    Call(0x4058a0,{0,where},{P(s)});
}
static void Case(Data& grid,U rules,U n) {
    TipCase p(n);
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
    U upgrades[3][8]{};
    for (U i=0;i<3;++i) {
        U obj=driver.units[i].Address();
        Word(obj+0x180)=P(driver.view.army);
        Word(obj+0x5c0+0x68)=BitsOf(p.rate);
        Word(obj+0x5c0+0x84)=BitsOf(p.energy);
        Word(obj+0x5c0+0x88)=BitsOf(p.mass);
        Word(obj+0x5c0+0x8c)=BitsOf(p.duration);
        const char* key=(n+i)%7 ? "MoDuLe" : "other";
        upgrades[i][0]=(n+i)%9==5;
        std::strcpy(reinterpret_cast<char*>(upgrades[i]+2),key);
        upgrades[i][6]=std::strlen(key);
        upgrades[i][7]=15;
        Word(obj+0x530)=P(upgrades[i]); Word(obj+0x534)=P(upgrades[i]+8);
        if ((n+i)%5==3) driver.q[i].Add(driver.commands[2],3,~0u);
    }
    driver.view.army[0x98/4]=BitsOf(p.supplyEnergy);
    driver.view.army[0x9c/4]=BitsOf(p.supplyMass);
    for (auto& label:labels) {
        label=Control{};
        label.Rect(0,0,p.width,p.height);
    }
    U scene[64]{};
    Control slot,bar;
    slot.Rect(p.left,p.top,p.right-p.left,p.bottom-p.top);
    slot.a[0x50/4]=product;
    bar.Rect(132,455,589,95);
    Word(0x18f37f8)=1;
    std::memcpy(reinterpret_cast<void*>(0x18f3800),reinterpret_cast<void*>(driver.Selection()),12);
    Word(0x18f38a4)=p.bar?P(&bar):0;
    Word(0x18f4f78)=P(scene);
    Word(0x18f4fac)=P(labels+8);
    Word(0x18f4fb0)=P(labels+8);
    std::memcpy(reinterpret_cast<void*>(0x18f5008),labels[0].a+2,28);
    std::memcpy(reinterpret_cast<void*>(0x18f4fd0),labels[1].a+2,28);
    *reinterpret_cast<unsigned char*>(0x151deee)=p.enabled;
    Call(0xbdba80,{},{P(&slot),0,0,0,0,0,0,15});
    bool shown=scene[0x24/4];
    if (shown!=p.enabled) std::abort();
    Call(0xbdbde0,{},{P(&slot),0,0,0,0,0,0,15});
    if (scene[0x24/4] || Word(0x18f3880) || (Word(0x18f505c)&255)) std::abort();
    if (!shown) {
        std::puts("-");
        return;
    }
    bool titleOnly=labels[1].a[0x78/4];
    auto* rect=labels[titleOnly?1:0].a;
    PrintTip(rect[2],rect[4],rect[3]-rect[2],rect[5]-rect[4],labels[titleOnly?7:2].text,
             labels[3].text,labels[4].text,labels[5].text,labels[6].text,
             labels[4].a[0xe8/4]==warning,labels[5].a[0xe8/4]==warning);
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
