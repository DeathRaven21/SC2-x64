#include "weapon.h"
#include "anim.h"
#include "blueprint_vector.h"
#include "../weaponvec_fixture.h"

namespace weaponvec {
using abilityvec::Check;
using abilityvec::Vector;

struct Rules : rules32::Rules {
    weapon32::Weapon items[4]{};
    Rules() : rules32::Rules(0xac) {
        vt[0xac/4]=P(reinterpret_cast<void*>(FindWeapon));
        for (U i=1;i<=4;++i) items[i-1].Init(*this,Id(i));
    }
    ~Rules() { for (auto& item:items) item.Drop(); }
    U Get(U i) { return i ? P(&items[i-1]) : 0; }
    static U __thiscall FindWeapon(Rules* self,stats32::Text* name) {
        return self->Get(LookupId(std::string(name->c_str(),name->size)));
    }
};

struct Driver {
    Rules rules;
    Vector data;
    U type=Lookup(0x153a358),ptr=Lookup(0x153a08c),item=Lookup(weapon32::Descriptor);
    U index=Call(Slot(type,6),{0,type}),pointer=Call(Slot(ptr,7),{0,ptr});
    U owner[2]{P(&data),type};

    Driver() {
        Check(type==0x1938350 && Word(type+8)==16 && index==type+0x64 && !Call(Slot(type,7),{0,type}));
        Check(Word(type+20)==0x59b500 && Word(type+28)==0x59b3b0);
        Check(ptr==0x1935430 && Word(ptr+8)==4 && Word(ptr+0x60)==1 && pointer==ptr+0x64);
        Check(Call(Slot(ptr,6),{0,ptr})==pointer && !Word(ptr+20) && !Word(ptr+28) && !Word(ptr+0x5c));
        Check(Call(0x5a76d0)==item && Call(0x59b620)==ptr);
        U funcs[26]{};
        Call(0x59f410,{P(funcs)});
        Call(0x59f420,{P(funcs)});
        for (U i:{0u,1u,3u,4u}) Check(funcs[18+i]==Word(ptr+0x48+4*i));
        for (auto t:{ptr,type}) {
            Check(Call(0xb5c9c0,{},{P(anim32::Name(t))})==t);
            std::printf("%s %d\n",anim32::Name(t),int(Word(t+12)));
            U copy[26]{};
            Call(0xb5cb00,{0,P(copy)});
            copy[0]=Word(t);
            copy[25]=Word(t+100);
            Call(Slot(t,9),{0,P(copy)});
            Call(Slot(t,2),{0,P(copy)},{0});
            Check(copy[0]==0x131f4a4);
        }
        for (U k=0;k<=4;++k) CheckSlot(k);
        Call(0x5985e0,{P(&data)});
    }
    ~Driver() { Call(0x5985f0,{0,0,0,0,P(&data)}); }
    void CheckSlot(U k) {
        U p=rules.Get(k),slot=rules.Get(1);
        U ref[2]{},obj[2]{};
        Check(Call(0x5a4340,{},{P(ref),P(&p)})==P(ref) && ref[0]==P(&p) && ref[1]==ptr);
        Check(Call(0x5a53b0,{},{P(ref)})==P(&p) && Call(0x5a1300,{P(ref)})==P(&p));
        reftest::Text text;
        Call(Slot(ptr,4),{0,ptr},{P(&text),P(ref)});
        PointerText(std::string(reftest::Data(text),text.size),reinterpret_cast<void*>(p));
        Check(Call(Slot(pointer,1),{0,pointer},{P(&p)})==U(!!k));
        const U offset=k==1 ? 3 : 0;
        Check(Call(Slot(pointer,0),{0,pointer},{P(obj),P(&p),offset})==P(obj));
        Check(obj[1]==item && obj[0]==rules.Get(k+offset));
        Check(Call(0x5a5fa0,{},{P(obj)})==obj[0]);
        U src[]={p,item,0,0,1};
        Call(Slot(pointer,3),{0,pointer},{P(&slot),P(src)});
        Check(slot==p);
        src[0]=rules.ref[0];
        src[1]=rules.ref[1];
        Call(Slot(pointer,3),{0,pointer},{P(&slot),P(src)});
        Check(!slot);
        Check(Call(0x5a0ed0,{p,0,0,0,P(obj)})==P(obj) && obj[0]==p && obj[1]==item);
        U out[2]{};
        auto fn=[&](U i) { return Word(ptr+0x48+i*4); };
        Check(Call(fn(0),{},{P(out)})==P(out) && out[1]==ptr && out[0]);
        Call(fn(2),{},{out[0]});
        Check(Call(fn(1),{},{P(out),P(ref)})==P(out) && out[1]==ptr && Word(out[0])==p);
        Call(fn(2),{},{out[0]});
        slot=rules.Get(2);
        Check(Call(fn(3),{},{P(out),P(&slot)})==P(out) && out[0]==P(&slot) && out[1]==ptr && slot==rules.Get(2));
        Check(Call(fn(4),{},{P(out),P(&slot),P(ref)})==P(out) && out[0]==P(&slot) && out[1]==ptr && slot==p);
        Check(Call(fn(4),{},{P(out),0,P(ref)})==P(out) && !out[0] && out[1]==ptr);
    }
    void Resize(U n) {
        U old=Call(0x59a0b0,{0,P(&data)});
        if (trial%3==2) Call(0x59caf0,{n,0,P(&data)});
        else if (trial%3==1) Call(0x59a060,{n,0,P(&data)});
        else Call(Slot(index,2),{0,index},{P(&data),n});
        Check(Call(Slot(index,1),{0,index},{P(&data)})==n);
        for (U i=old;i<n;++i) Check(!Word(data.begin+4*i));
    }
    void Reserve(U n) {
        Call(0x59c9f0,{0,P(&data)},{n});
        Check(Call(0x59a020,{P(&data)})>=n);
    }
    void Set(U i,U id) {
        U slot=Call(0x59a0c0,{P(&data),0,i});
        Check(slot==data.begin+4*i);
        Word(slot)=rules.Get(id);
    }
    void Expect(U i,U id) {
        U slot=Call(0x59cb50,{P(&data),0,i});
        Check(slot==data.begin+4*i && Word(slot)==rules.Get(id));
    }
    void Insert(U i,U id) {
        U extra=rules.Get(id),result=0;
        Check(Call(0x59a0d0,{0,0,P(&extra),0,0,P(&data)},{P(&result),data.begin+4*i})==P(&result));
        Check(result==data.begin+4*i);
    }
    void Erase(U i) {
        U slot=data.begin+4*i,result=0;
        Check(Call(0x59a120,{},{P(&data),P(&result),slot,slot+4})==P(&result) && result==slot);
    }
    void Append(U id) {
        U extra=rules.Get(id);
        Call(0x598620,{0,0,P(&data),0,0,P(&extra)});
    }
    void Verify(Vector& v,bool loaded) {
        Check(Call(Slot(index,1),{0,index},{P(&v)})==Count());
        U begin=0,end=0;
        Call(0x59a040,{P(&begin),P(&v)});
        Call(0x59a050,{P(&end),P(&v)});
        Check(begin==v.begin && end==v.end && end-begin==4*Count());
        for (U i=0;i<Count();++i) {
            U ref[2]{};
            Check(Call(Slot(index,0),{0,index},{P(ref),P(&v),i})==P(ref));
            Check(ref[0]==v.begin+4*i && ref[1]==ptr && Word(ref[0])==rules.Get(Expected(i,loaded)));
        }
    }
    void Save(FILE* file,U n) {
        bvser32::Writer out(file);
        rules.Bind(out);
        Vector previous;
        for (trial=0;trial<n;++trial) {
            Fill(*this);
            Vector copy;
            Check(Call(0x5a30e0,{},{P(&copy),P(&data)})==P(&copy));
            Verify(copy,false);
            Check(Call(0x5a31a0,{},{P(&previous),P(&copy)})==P(&previous));
            Verify(previous,false);
            if (trial%2) Call(trial%4==1 ? 0x5a1750 : 0x5a0980,{0,P(&copy),P(&data)});
            Verify(data,false);
            Call(0x5985f0,{0,0,0,0,P(&copy)});
            reftest::Text text;
            Call(Slot(type,4),{0,type},{P(&text),P(owner)});
            Lexical(anim32::Name(type),std::string(reftest::Data(text),text.size),&data);
            Call(0xb66df0,{P(&out),0,0,0,type},{P(&data),P(owner)});
            U extra=rules.Get(Source(Count()));
            if (trial%3==0) Check(Call(0x5a5540,{P(owner),extra},{P(&out)})==P(&out));
            if (trial%3==1) Check(Call(0x5a0990,{P(&extra),P(owner)},{P(&out)})==P(&out));
            if (trial%3==2) Call(0x5a2110,{P(&extra),P(owner),0,0,0,P(&out)});
            if (!trial) Call(0xb66e90,{0,0,0,0,0,P(&out)},{P(rules.ref),1,P(owner)});
        }
        Call(0x59a1b0,{0,0,0,0,P(&previous)});
    }
    void Load(FILE* file,U n) {
        bvser32::Reader in(file);
        rules.Bind(in);
        for (trial=0;trial<n;++trial) {
            Call(0xb66560,{type,0,0,0,P(&in)},{P(&data),P(owner)});
            Verify(data,true);
            U extra=rules.Get(4);
            if (trial%3==0) Check(Call(0x5a54e0,{P(owner),0,0,0,P(&in),P(&extra)})==P(&in));
            if (trial%3==1) Check(Call(0x5a0970,{P(owner),P(&in),0,0,0,P(&extra)})==P(&in));
            if (trial%3==2) Call(0x5a2100,{P(owner),0,0,0,P(&in),P(&extra)});
            Check(extra==rules.Get(Expected(Count(),true)));
            if (!trial) {
                extra=rules.Get(1);
                Call(0x5a54e0,{P(owner),0,0,0,P(&in),P(&extra)});
                Check(!extra);
            }
        }
    }
};
} // namespace weaponvec

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    anim32::RegisterBase();
    for (uint32_t a:{0x10655e0u,0x1065600u,0x1067cf0u,0x1067d10u,0x1067e10u,0x1067e30u,0x1068a30u}) Call(a);
    weapon32::RegisterWeapon();
    Call(0x1069ed0);
    Call(0x59b620);
    Call(0xb661b0);
    abilityvec::Cases<weaponvec::Driver,1>(argc>1 ? std::atoi(argv[1]) : 256,"weaponvec32.tmp",0);
    abilityvec::Check(!weapon32::Word(Call(0x5488b0)+0x24));
    for (uint32_t fn:{0x10a1190u,0x10a1310u,0x10a1370u,0x10a13a0u,0x10a1950u}) Call(fn);
}
