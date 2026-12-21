#include "ability_runtime.h"
#include "../ability_fx_fixture.h"

namespace abilityfx {
using modifiers::Literal;
using modifiers::Word;
using modifiers::Byte;
struct Effect {
    U* vt;
    U head=0,id=0;
    static void __thiscall Set(Effect*,U index,float scale) { Show(index);Show(Bits(scale)); }
    Effect() {
        static U methods[13]{};
        methods[12]=P(reinterpret_cast<void*>(Set));vt=methods;
    }
    void Expire() {
        if (head) { Check(!Word(head+4));Word(head)=0;head=0; }
    }
};
struct Original {
    U* vt;
    unit32::Unit unit;
    U u=unit.Obj(),sim[0x8d0/4]{},army[3]{},task[0xac/4]{},p=P(task),weapon=0;
    Effect effects[32];
    U count=0;
    static U __thiscall Find(Original* a,const reftest::Text* text) {
        std::string name(reftest::Data(*text),text->size);
        std::printf("{%s}",name.c_str());
        return name=="miss"?0:P(&a->weapon);
    }
    void Lookup(const char* name,bool has) {
        Word(u+0x848)=has?P(this):0;
        reftest::Text id;
        id.assign(name,std::strlen(name));
        auto* data=reinterpret_cast<U*>(&id);
        Show(Call(0x79c9b0,{},{u,data[0],data[1],data[2],data[3],data[4],data[5],data[6]})==P(&weapon));
        id.size=0;id.capacity=15;
    }
    template<bool attached> static Effect* __thiscall New(Original* a,U entity,int bone,const char* path,int index,bool flag) {
        Check(entity==a->unit.Entity() && a->count<32);
        Trace(attached,bone,path,index,flag);
        auto& effect=a->effects[a->count++];
        Check(!effect.head);effect.id=a->count;
        return &effect;
    }
    Original() {
        static U methods[16]{};
        methods[3]=P(reinterpret_cast<void*>(New<true>));
        methods[4]=P(reinterpret_cast<void*>(New<false>));
        methods[8]=P(reinterpret_cast<void*>(Find));
        vt=methods;Word(p+0x1c)=u;Word(p+0x20)=P(sim);Word(P(sim)+0x8c8)=P(this);
    }
    void Run(const Sample& s) {
        count=0;army[2]=s.army;Word(u+0x1b0)=s.owner?P(army):0;
        U definitions[3][10]{},list[4]{0,P(definitions),P(definitions+s.definitions)};
        U names[3][7]{},paths[3][7]{};
        for (U j=0;j<3;++j) { Literal(P(names+j),bones[j]);Literal(P(paths+j),emitters[j]); }
        for (U j=0;j<s.definitions;++j) {
            auto& d=definitions[j];
            d[0]=Bits(s.scale);
            d[2]=P(names);d[3]=P(names+(s.boneCount+j)%4);
            d[6]=P(paths);d[7]=P(paths+(s.emitterCount+j)%4);
            Byte(P(d)+36)=s.attach^(j&1);Byte(P(d)+37)=s.useOwner^(j>1);
        }
        Call(0x6b2380,{},{p,P(list),s.save});
        U begin=Word(p+0x5c),end=Word(p+0x60),size=(end-begin)/8;
        Show(size);Check(size==(s.save?count:0));
        for (U i=0;i<size;++i) {
            Check(Word(begin+8*i)==P(&effects[i].head) && effects[i].head==begin+8*i);
            if (i%3==0) effects[i].Expire();
        }
        for (U i=0;i<size;++i) Show(Word(begin+i*8)?effects[i].id:0);
        for (U i=0;i<size;++i) if (Word(begin+i*8)) {
            Show(0xd0+effects[i].id);effects[i].Expire();
        }
        Call(0x6b2f40,{0,0,0,0,p+0x58});
        Check(!Word(p+0x5c) && !Word(p+0x60) && !Word(p+0x64));
    }
};
} // namespace abilityfx
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return abilityfx::Cases<abilityfx::Original>(argc,argv);
}
