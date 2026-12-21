#include "unit_types.h"
#include "../unitbp_fixture.h"
#include "statvalues.h"

namespace unitbp {
using namespace bptest;
static U unitType;
void Setup(bool binary) {
    unit32::Register();
    Call(0x1069950);
    Call(0x1069ef0);
    unitType=Lookup(0x1539c60);
    Call(0xb661b0);
    if (binary) return;
    Describe(0x1539d98,0x114);
    Describe(0x1539dc4,0xb4);
    Describe(0x1539df0,0xc8);
    Describe(0x1539e1c,0x90);
    Describe(0x1539e44,0x2c);
    Describe(0x1539c34,0x80);
    Describe(0x1539e74,0x30);
    Describe(0x1539ea0,0x40);
    Describe(0x1539ecc,0xc8);
    Describe(0x1539ef0,0x60);
    Describe(0x1539bd8,0x70);
    Describe(0x1539f28,0x8);
    Describe(0x1539f58,0x44);
    Describe(0x1539f84,0x38);
    Describe(0x1539fac,0xe0);
    Describe(0x1539fd8,0x24);
    Describe(0x153a004,0x18);
    Describe(0x153a034,0x24);
    Describe(0x153a05c,0x38);
    Describe(0x1539c60,0x900);
}

struct Rules : rules32::Rules {
    Trace trace;
    U weapons[4]{};
    explicit Rules(int i) : rules32::Rules(0x3c),trace(i) {
        vt[0x24/4]=P(reinterpret_cast<void*>(Closest));
        vt[0xac/4]=P(reinterpret_cast<void*>(Weapon));
        vt[0xd4/4]=P(reinterpret_cast<void*>(Shadow));
    }
    static const Footprint* __thiscall Closest(Rules* self,const Footprint* area,const char* name) {
        int index=self->trace.Match(*area,name);
        return index<0 ? nullptr : &self->trace.selected[index];
    }
    static U __thiscall Weapon(Rules* self,stats32::Text* id) {
        int index=self->trace.Lookup(std::string(id->c_str(),id->size));
        return index<0 ? 0 : P(self->weapons+index);
    }
    static bool __thiscall Shadow(Rules* self,stats32::Text* text) {
        std::string name(text->c_str(),text->size);
        if (!self->trace.Resolve(name)) return false;
        Call(0x405770,{0,P(text)},{P(name.data()),U(name.size())});
        return true;
    }
};

static U Create(U type,rules32::Rules& rules) {
    reftest::Text text;
    text.assign("initial",7);
    U obj=P(std::calloc(1,Word(type+8)));
    for (U off:{0x66c,0x670,0x674}) Word(obj+off)=0xcf1ab31e;
    int first=rules.ordinal+1;
    Check(Call(0x590ad0,{0,P(&rules)},{obj,P(&text)})==obj);
    for (U off:{0x66c,0x670,0x674}) {
        Check(Word(obj+off)==0xcf1ab31e);
        Word(obj+off)=0;
    }
    Check(Word(obj+4)==P(&rules) && Word(obj+0x5c)==U(first) && Word(obj+0x198+0x5c)==U(first+1));
    Check(Word(obj+0x3a8)==P(&rules) && Word(obj+0x578)==P(&rules));
    CheckObject(obj,type);
    CheckObject(obj+0x368,Lookup(0x1539bd8));
    CheckObject(obj+0x7ec,Lookup(0x1539c34));
    Check(Call(Slot(obj,5),{0,obj})==obj && !(Call(Slot(obj,4),{0,obj})&255));
    U category[10]{},helper=P(&rules);
    Check(Call(0x5a7710,{P(category),P(&helper)})==P(category));
    Check(category[0]==helper && !category[2] && category[4]==P(category+8) &&
          category[5]==category[4] && category[6]==P(category+10) && category[7]==category[4]);
    U ref[2]{};
    Check(Call(0x5a02c0,{obj,0,0,0,P(ref)})==P(ref) && ref[0]==obj && ref[1]==type);
    Call(0x5a3630,{},{P(ref),obj});
    Check(ref[0]==obj && ref[1]==type);
    return obj;
}

std::string Apply(Environment& env,int pass) {
    Rules rules(pass);
    U obj=Create(unitType,rules);
    auto result=U32(env.Apply(obj,unitType));
    entitytest::trace.clear();
    result+=env.Snapshot(obj,unitType);
    for (int repeat=0;repeat<(pass<0 ? 1 : 2);++repeat) {
        if (repeat) Call(0x405770,{0,obj+0x158},{P("/skip"),5});
        Call(Slot(obj,3),{0,obj});
        result+=env.Snapshot(obj,unitType);
        result+=U32(Call(Slot(obj,4),{0,obj})&255);
        result.append(reinterpret_cast<char*>(obj+0xdc),32);
        for (U off:{0x7e4,0x7e8}) {
            U ptr=Word(obj+off);
            result+=U32(ptr ? 1+(ptr-P(&rules.trace.selected))/16 : 0);
        }
        result+=U32((Word(obj+0x8e8)-Word(obj+0x8e4))/4);
        for (U p=Word(obj+0x8e4);p!=Word(obj+0x8e8);p+=4)
            result+=U32((Word(p)-P(rules.weapons))/4);
    }
    Call(Slot(obj,2),{0,obj},{1});
    return result+rules.trace.log+entitytest::trace;
}
void Archive(int n) {
    catalogtest::Driver driver(unitType,0x3c,Create);
    catalogtest::Run(driver,n,false,"unit32.tmp");
}
void Finish() {
    for (U key:{0x1539d98,0x1539dc4,0x1539df0,0x1539e1c,0x1539e44,0x1539c34,0x1539e74,0x1539ea0,0x1539ecc,
               0x1539ef0,0x1539bd8,0x1539f28,0x1539f58,0x1539f84,0x1539fac,0x1539fd8,0x153a004,
               0x153a034,0x153a05c,0x1539c60})
        ReleaseType(Lookup(key));
    Call(0x10a1160);
    Call(0x10a1130);
    for (U fn=0x10a10d0;fn>=0x10a09b0;fn-=0x60) Call(fn);
    Check(!Word(0x18d1e5c) && !Word(0x18d2404));
    Call(0x10a16a0);
    Call(0x10a0890);
    entitytest::Shutdown();
}
} // namespace unitbp

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return unitbp::Run(argc,argv);
}
