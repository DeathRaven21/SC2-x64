#include "statvalues.h"
#include "sim_unit_map.h"
#include "blueprint.h"
#include "../hoverunit_fixture.h"

namespace hoverunit {
using bvser32::Word;
struct Widget {
    U a[64]{};
    U visible=0;
    std::string label;
    float Fill() const { float f; std::memcpy(&f,a+0xa4/4,4); return f; }
};
static Widget groups[6][24];
static U active,category[10],mask,wrapper;
static std::string icon;
static U __cdecl Lua() { return wrapper; }
static U __thiscall Category(void*,const char* key) {
    mask=std::strcmp(categories[active],key)==0;
    return P(category);
}
// The real visibility call leaves the caller's loop index and floating
// constants live in EAX, XMM1 and XMM3.
static __attribute__((naked)) void ShowWidget() {
    __asm__("movl 4(%esp),%edx; movl %edx,256(%ecx); ret $8");
}
static void __stdcall Assign(Widget* w,U* str,U,U) {
    w->label.assign(str[6]<16?reinterpret_cast<const char*>(str+1):
                    reinterpret_cast<const char*>(str[1]),str[5]);
}
static void __stdcall Icon(const char* path) { icon=path; }
static void Init(U address,const char* s) {
    stats32::Init(*reinterpret_cast<stats32::Text*>(address),s);
}
struct Player {
    script32::State vm;
    U view[0x600/4]{},panel[0x910/4]{},army[16]{},other[16]{},armies[1]{P(army)};
    U unit[0x730/4]{},bp[0x900/4]{},child[4][0x730/4]{},carry[4][0x900/4]{};
    U vt[0x100/4]{},rules[16]{P(vt)};
    unitmap32::DB<6> map;
    U entity[0x1c0/4]{0x139f18c};
    Player() {
        HookJump(0xb121c0,reinterpret_cast<void*>(ShowWidget));
        HookJump(0xb1b3d0,reinterpret_cast<void*>(Assign));
        HookJump(0xb17f00,reinterpret_cast<void*>(Icon));
        HookJump(0xac1100,reinterpret_cast<void*>(Lua));
        wrapper=P(vm.wrapper);
        blueprint32::Run(vm,script);
        blueprint32::Get(wrapper,reinterpret_cast<U*>(0x18f50a8),"module");
        Init(0x18f5340,"/textures/ui/common/icons/hud/units");
        Word(0x18ca63c)=P(view);
        Word(0x18f3b28)=P(panel);
        reinterpret_cast<unsigned char*>(panel)[0x8e1]=1;
        for (U address:{0x18f3b25,0x18f77c4,0x18f3314,0x18ca540,0x18f50a5})
            *reinterpret_cast<unsigned char*>(address)=0;
        view[0x408/4]=P(armies);
        view[0x30/4]=P(rules);
        vt[0xc8/4]=P(reinterpret_cast<void*>(Category));
        category[4]=P(&mask); category[5]=P(&mask+1);
        U slot=0x18f50bc;
        for (auto& group:groups) for (auto& widget:group) {
            Word(slot)=P(&widget);
            slot+=4;
        }
        unit[0]=0x13a094c;
        unit[0xc/4]=P(view);
        unit[0x1c0/4]=0x13a09e4;
        unit[0x1ac/4]=P(bp);
        view[0x60/4]=P(map.head);
        view[0x64/4]=map.size;
        unit[0xb8/4]=P(attached);
        unit[0xbc/4]=P(attached+7);
        for (U i=0;i<6;++i) map.nodes[i].key=attached[i];
        map.nodes[4].value=P(entity);
        for (U i=0;i<4;++i) {
            child[i][0]=0x13a094c;
            child[i][0x1c0/4]=0x13a09e4;
            child[i][0x1ac/4]=P(carry[i]);
            carry[i][0x7f8/4]=i?i+2:~0u;
            map.nodes[i].value=P(child[i]);
        }
        reinterpret_cast<unsigned char*>(child[1])[0x15d]=1;
        reinterpret_cast<unsigned char*>(child[3])[0x15c]=1;
        for (U i=0;i<7;++i) {
            U expected=i<6 ? map.nodes[i].value : 0;
            if (Call(0xaae1f0,{P(unit),0,i})!=expected) std::abort();
        }
        Init(P(bp)+8,"unit");
    }
    ~Player() {
        blueprint32::Release(reinterpret_cast<U*>(0x18f50a8));
        for (U address:{P(bp)+8,0x18f5340u}) Call(0x4034a0,{0,address});
    }
    Output Show(const Input& p) {
        for (auto& group:groups) for (auto& widget:group) {
            widget=Widget{};
            widget.a[0x84/4]=1;
        }
        icon.clear();
        active=p.category;
        view[0x51c/4]=p.point?P(unit)+8:0;
        view[0x50c/4]=!p.thumbnail;
        Word(0x18f3f28)=p.thumbnail && p.point?P(unit):0;
        unit[0x180/4]=p.owned?P(army):P(other);
        unit[0x698/4]=p.flags;
        unit[0x64/4]=Raw(p.health);
        unit[0x68/4]=Raw(p.maximum);
        unit[0x258/4]=Raw(p.shield);
        unit[0x25c/4]=Raw(p.capacity);
        unit[0x240/4]=p.level;
        unit[(0x5c0+0x5c)/4]=Raw(p.energy);
        unit[(0x5c0+0x60)/4]=Raw(p.mass);
        unit[(0x5c0+0x64)/4]=Raw(p.research);
        unit[(0x5c0+0xa4)/4]=p.slots;
        bp[0x47c/4]=p.hide;
        Init(P(bp)+0x24,p.desc);
        Init(P(bp)+0x480,p.title);
        Init(P(bp)+0x698,p.xp);
        Init(P(unit)+0x2a0,p.custom);
        Call(0xc1ae20);
        for (U address:{P(bp)+0x24,P(bp)+0x480,P(bp)+0x698,P(unit)+0x2a0}) Call(0x4034a0,{0,address});
        Output out;
        for (int i=0;i<6;++i) {
            auto* w=groups[i];
            if (!w[0].visible) continue;
            if (out.group) std::abort();
            out.group=i+1;
            out.health=w[1].visible;
            out.hp=w[4].Fill();
            out.shield=w[5].Fill();
            out.vet=w[6].Fill();
            out.title=w[7].label;
            out.description=w[8].label;
            out.life=w[10].label;
            out.protection=w[11].label;
            out.rank=w[12].label;
            out.mass=w[13].label;
            out.energy=w[14].label;
            out.research=w[15].label;
            out.count=w[16].label;
            for (int j=0;j<5;++j) if (w[19+j].visible) out.rankMask|=1u<<j;
            out.icon=icon;
        }
        return out;
    }
};
} // namespace hoverunit

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    stats32::PrepareValues(true);
    return hoverunit::Run<hoverunit::Player>(argc,argv);
}
