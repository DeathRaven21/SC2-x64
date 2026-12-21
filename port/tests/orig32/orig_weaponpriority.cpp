#include "entity_category.h"
#include "blueprint_types.h"
#include "unit_runtime.h"
#include "unit_weapon.h"
#include "../weaponpriority_fixture.h"

namespace wpriority {
using namespace bvser32;
using category32::Category;
struct Rules final : rules32::Rules {
    Category values[7]{};
    static Category* __thiscall LookupCategory(Rules* self,const char* name) {
        std::printf("{%s}",name);
        for (U i=0;i<7;++i) if (!std::strcmp(categories[i],name)) return self->values+i;
        std::abort();
    }
    static U __thiscall Projectile(Rules* self,reftest::Text* name) {
        std::printf("(%s)",reftest::Data(*name));
        return self->reply;
    }
    Rules(): rules32::Rules(0x48) {
        vt[0xc8/4]=P(reinterpret_cast<void*>(LookupCategory));
        vt[0x48/4]=P(reinterpret_cast<void*>(Projectile));
        for (U i=0;i<7;++i) {
            auto& c=values[i];
            c.Init();
            if (i%2) c.helper=P(this);
            for (U j=0;j<i;++j) c.Add(32*i+j*j*11);
        }
    }
    ~Rules() { for (auto& c:values) c.Reset(); }
};
struct Silo {
    U methods[2]{0,P(reinterpret_cast<void*>(RefreshWeapons))};
    U vt=P(methods);
    static void __thiscall RefreshWeapons(void*) { Emit(0x528); }
};
struct Original {
    U sim[0xb70/4]{},bp[0x3c0/4]{},shell[0x280/4]{};
    unit32::Unit unit;
    Rules rules;
    Silo silo;
    weaponunit32::Weapon weapon;
    U w=weapon.Obj(),v=w+0x160,list,idx;
    Original() {
        for (U a:{0x107c9a0,0xb661b0}) Call(a);
        list=bptest::Describe(0x1557050,16);
        idx=Call(0x7e62c0,{0,list});
        Check(idx==list+0x64 && list==Call(0x7eb3b0));
        Check(Word(list+28)==0x7e6ca0 && Word(list+20)==0x7e6e60);
        Word(P(sim)+0x8cc)=P(&rules);
        Word(w+0x44)=P(sim);Word(w+0x48)=P(bp);Word(w+0x54)=unit.Obj();
        Call(0x7e5f70,{v});
    }
    ~Original() {
        Call(0x7e5f80,{0,0,0,0,v});
        bptest::ReleaseType(list);
        Call(0x10af070);Call(0x10aefe0);
    }
    void Projectile(const char* name,bool attached,bool hit) {
        Word(unit.Obj()+0x860)=attached?P(&silo.vt):0;
        rules.reply=hit?P(shell):0;
        Word(w+0x4c)=hit?0:P(shell);
        reftest::Text text;
        text.assign(name,std::strlen(name));
        Call(0x7de5b0,{0,0,0,0,w},{P(&text)});
        Emit(Word(w+0x4c)==P(shell));
    }
    void Reset(U n,U start) {
        reftest::Text names[12];
        for (U i=0;i<n;++i) {
            auto* str=categories[(start+i)%7];
            names[i].assign(str,std::strlen(str));
        }
        Word(P(bp)+0x3b0)=P(names);
        Word(P(bp)+0x3b4)=P(names+n);
        Call(0x7de500,{},{w});
        Word(P(bp)+0x3b0)=Word(P(bp)+0x3b4)=0;
    }
    U Begin() const { return Word(v+4); }
    U Size() const { return (Word(v+8)-Begin())/40; }
    void Clear() { Call(0x7d8050,{v}); }
    void Reserve(U n) { Call(0x7e73f0,{0,v},{n}); }
    void Insert(U at,U n,U src) { Call(0x7d81e0,{},{v,Begin()+40*at,n,Begin()+40*src}); }
    void Resize(U n) { Call(0x7e62f0,{0,idx},{v,n}); }
    void Copy(U k) {
        U copy[4]{};
        Check(Call(0x7e9090,{},{P(copy),v})==P(copy));
        Resize(k);
        Call(0x7e9140,{v},{P(copy)});
        Call(0x7e69f0,{0,0,0,0,P(copy)});
    }
    void Trace() {
        U first=0,last=0;
        Call(0x7d8090,{P(&first),v});Call(0x7d80a0,{P(&last),v});
        Check(first==Begin() && last==Word(v+8));
        Call(0x7d81a0,{P(&last)},{first});Check(first==last);
        Check(Call(0x7d81b0)==0x6666666 && Call(0x7d8070,{0,v})==(Word(v+12)-Begin())/40);
        Check(Call(0x7e62d0,{0,idx},{v})==Size());
        bptest::Lexical(list,v);
        for (U i=0;i<Size();++i) {
            U ref[2]{};
            Call(0x7e6330,{0,idx},{P(ref),v,i});
            Check(ref[1]==Lookup(0x1539198) && ref[0]==Begin()+40*i);
            auto& c=*reinterpret_cast<Category*>(ref[0]);
            Emit(c.helper==P(&rules));Emit(c.first);
            for (U* p=c.begin;p!=c.end;++p) Emit(*p);
            std::putchar('/');
        }
    }
    void Encode(FILE* file,U k) {
        Writer a(file);
        rules.Bind(a);
        if (k%2) Call(0x7eb300,{},{P(&a),v,0});
        else a.Write(list,reinterpret_cast<void*>(v));
    }
    void Decode(FILE* file,U k) {
        Reader a(file);
        rules.Bind(a);
        if (k%2) Call(0x7eb2d0,{0,0,0,0,P(&a)},{v,0});
        else a.Read(list,reinterpret_cast<void*>(v));
    }
};
} // namespace wpriority
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    blueprint32::Register();
    rules32::RegisterRules();
    category32::RegisterCategory();
    return actorser::Cases<wpriority::Cases<wpriority::Original>>(argc,argv,"weaponpriority32.tmp");
}
