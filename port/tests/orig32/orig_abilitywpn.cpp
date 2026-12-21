#include "ability_runtime.h"
#include "weapon_script.h"
#include "../ability_weapon_fixture.h"

namespace abilitywpn {
using modifiers::Word;
using modifiers::Byte;
using modifiers::Literal;
struct Slot : weaponvm::Script {
    U bp[0x3c0/4]{},task[10]{};
    Slot() : Script(firetask::setup) {
        Word(w+0x48)=Word(w+0xa4)=P(bp);Word(w+0x58)=P(task);
    }
};
struct Original {
    U* vt;
    unit32::Unit unit;
    Slot slots[4];
    U u=unit.Obj(),task[0xac/4]{},p=P(task),count=0;
    U event[9]{},enable[6][7]{},disable[6][7]{};
    static U __thiscall Count(Original* a) { Show(0xc0+a->count);return a->count; }
    static U __thiscall At(Original* a,U i) {
        Show(0xa0+i);Check(i<a->count);return a->slots[i].w;
    }
    static U __thiscall Find(Original* a,const reftest::Text* name) {
        std::string id(reftest::Data(*name),name->size);
        std::printf("<%s>",id.c_str());
        for (U j=0;j<a->count;++j) if (id==labels[j]) return a->slots[j].w;
        return 0;
    }
    static void __thiscall Waiting(Original* a,U w,bool waiting) {
        for (U j=0;j<a->count;++j) if (a->slots[j].w==w) {
            Show((waiting?0xd0:0xe0)+j);return;
        }
        Check(false);
    }
    Original() {
        static U methods[41]{};
        methods[6]=P(reinterpret_cast<void*>(Count));methods[7]=P(reinterpret_cast<void*>(At));
        methods[8]=P(reinterpret_cast<void*>(Find));methods[40]=P(reinterpret_cast<void*>(Waiting));
        vt=methods;Word(p+0x1c)=u;Word(u+0x848)=P(this);
        for (U j=0;j<4;++j) {
            Literal(P(slots[j].bp)+0x2e8,labels[j]);
            Word(slots[j].w+0x50)=P(this);Word(slots[j].w+0x54)=u;
        }
        for (U j=0;j<6;++j) { Literal(P(enable+j),order[j]);Literal(P(disable+j),order[5-j]); }
        event[1]=P(enable);event[5]=P(disable);
    }
    ~Original() {
        Call(0x6b3110,{0,0,0,0,p+0x7c});
        Check(!Word(p+0x80) && !Word(p+0x84) && !Word(p+0x88));
        reftest::Text name;
        name.assign(labels[2],std::strlen(labels[2]));
        Call(0x6b1f90,{0,0,0,0,P(&name)});
        Check(!name.size && name.capacity==15);
        name.assign(labels[2],std::strlen(labels[2]));
        Call(0x6b9450,{0,0,0,0,P(&name)});
        Check(!name.size && name.capacity==15);
    }
    void Prepare(const Sample& s) {
        count=s.count;Byte(u+0x9b2)=0;
        for (U j=0;j<4;++j) {
            Byte(slots[j].w+0x10c)=(s.mask>>j)&1;
            Byte(P(slots[j].bp)+0x130)=(s.manual>>j)&1;
        }
        event[8]=s.toggle;event[2]=P(enable+s.enables);event[6]=P(disable+s.disables);
    }
    void Capture() {
        Call(0x6b1df0,{0,p});
        U first=Word(p+0x80);
        Check(Word(p+0x84)-first==count*32);
        for (U j=0;j<count;++j) {
            auto& id=*reinterpret_cast<const reftest::Text*>(first+32*j);
            Check(std::string(reftest::Data(id),id.size)==labels[j]);Show(Byte(first+32*j+28));
        }
    }
    void Change() { Call(0x6b1cb0,{p},{P(event)}); }
    void Restore(U n) {
        count=n;Call(0x6b1fc0,{},{p});
        if (Word(p+0x84)-Word(p+0x80)!=4*32) return;
        // Keep all four entries during reserve and shift a long name through an erase.
        Call(0x6b3150,{0,p+0x7c},{9});
        U start=Word(p+0x80),where=0;
        Call(0x6b4060,{},{p+0x7c,P(&where),start+32,start+64});
        Check(where==start+32 && Word(p+0x84)==start+96);
        auto& name=*reinterpret_cast<const reftest::Text*>(where);
        Check(std::string(reftest::Data(name),name.size)==labels[2]);
    }
    void State() {
        Show(Byte(u+0x9b2));Byte(u+0x9b2)=0;
        for (auto& slot:slots) { Show(Byte(slot.w+0x10c));slot.Events(); }
    }
};
} // namespace abilitywpn
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();
    int rc=abilitywpn::Cases<abilitywpn::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
