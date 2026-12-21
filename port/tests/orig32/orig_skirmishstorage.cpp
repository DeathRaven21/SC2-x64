#include "skirmish_bp.h"
#include "../skirmishstorage_fixture.h"

namespace abilityvec {
static U Value(U k,U p) {
    switch (k) {
    case 0: return Word(p+68);
    case 1: case 3: {
        U stride=Word(items[k-1]+8),end=Word(p+8),begin=Word(p+4);
        U sum=(end-begin)/stride;
        for (U child=begin;child!=end;child+=stride) sum=sum*37+Value(k-1,child);
        return sum;
    }
    case 2: return Word(p+28);
    case 4: return Word(p+96);
    case 5: return Word(p+20);
    default: return U(floats::FromBits(Word(p+4)));
    }
}
struct Storage {
    Vector v;
    U stride=Word(items[kind]+8);
    U At(U i) const { return v.begin+stride*i; }
    Storage() {
        constexpr U ctor[]={0x583b80,0x57f270,0x583f10,0x57f2f0,0x57f380,0x57f3e0,0x57f430,0x57f470};
        Check(Call(ctor[kind],{P(&v)})==P(&v));
    }
    ~Storage() {
        constexpr U dtor[]={0x583b90,0x57f280,0x583f20,0x57f300,0x57f390,0x57f3f0,0x57f440,0x57f480};
        Call(dtor[kind],{P(&v),0,0,0,P(&v)});
        Check(!v.begin && !v.end && !v.cap);
    }
    Storage(const Storage& source) {
        constexpr U ctor[]={0x5868d0,0x589e30,0x5869f0,0x58a000,0x58a1c0,0x58a3e0,0x58a600,0x58a820};
        U self=P(&v),other=P(&source.v);
        if (!kind || kind>=5) Check(Call(ctor[kind],{},{self,other})==self);
        else Check(Call(ctor[kind],{0,other},{self})==self);
    }
    void Assign(const Storage& source) {
        constexpr U assign[]={0x58a9e0,0x589ed0,0x58ab50,0x58a0a0,0x58a270,0x58a490,0x58a6b0,0x58a8e0};
        U self=P(&v),other=P(&source.v),f=assign[kind];
        if (kind==3) Check(Call(f,{self,0,0,0,other})==self);
        else if (kind==4) Check(Call(f,{},{self,other})==self);
        else Check(Call(f,{self,0,0,0,self},{other})==self);
    }
    void Resize(U count) { abilityvec::Resize(indices[kind],P(&v),count); }
    void Reserve(U count) {
        constexpr U reserve[]={0x583ba0,0x582850,0x583f60,0x582b50,0x582e50,0x583190,0x5834e0,0x5837e0};
        if (!kind || kind==4) Call(reserve[kind],{},{P(&v),count});
        else Call(reserve[kind],{0,P(&v)},{count});
        Check((v.cap-v.begin)/stride>=count);
    }
    void Set(U i,U code) { Sample(kind,At(i),code,true); }
    void Swap(Storage& other) {
        constexpr U swap[]={0x589250,0x588f10,0x589560,0x587e30,0x588fd0,0x587f90,0x589090,0x589100};
        Call(swap[kind],{P(&v),P(&v),P(&other.v)});
        if (kind==1 || kind==4) {
            U f=kind==1 ? 0x588f80:0x589040;
            for (int i=0;i<2;++i) Call(f,{P(&v),0,P(&other.v)});
        }
    }
    void Append(const Storage& seed) {
        constexpr U append[]={0x583d60,0x582a00,0x5840f0,0x582d00,0x583020,0x583370,0x583670,0x583930};
        if (!kind || kind==6) Call(append[kind],{P(&v)},{seed.v.begin});
        else Call(append[kind],{P(&v),seed.v.begin,seed.v.begin,0,0,P(&v)});
    }
    void Clear() {
        constexpr U clear[]={0x58ae20,0x58aca0,0x58ae40,0x58ace0,0x58ad20,0x58ad60,0x58ada0,0x58adf0};
        Call(clear[kind],{P(&v),0,0,0,P(&v)});
    }
    void Insert(U i,U count,const Storage& from) {
        constexpr U insert[]={0x585b80,0x584290,0x586190,0x584690,0x584a90,0x584f00,0x585360,0x585730};
        U f=insert[kind],value=from.v.begin;
        if (kind==7) Call(f,{0,count,P(&v)},{At(i),value});
        else if (kind==6) Call(f,{0,count},{P(&v),At(i),value});
        else Call(f,{},{P(&v),At(i),count,value});
    }
    void Erase(U first,U last) {
        constexpr U erase[]={0x585a70,0x584230,0x586080,0x584630,0x584a30,0x584eb0,0x585320,0x5856f0};
        U f=erase[kind],result=0,p=P(&result);
        if (kind>=6) Call(f,{p,0,0,0,p,P(&v)},{At(first),At(last)});
        else if (kind==5) Call(f,{0,0,0,0,0,P(&v)},{p,At(first),At(last)});
        else Call(f,{},{P(&v),p,At(first),At(last)});
        Check(result==At(first));
    }
    void Verify(const Codes& expected) {
        ++ordinal;
        U count=(v.end-v.begin)/stride;
        Check(v.end<=v.cap && At(count)==v.end && count==expected.size());
        constexpr U begin[]={0x5859d0,0x5841d0,0x586010,0x5845d0,0x5849b0,0x584e20,0x585290,0x585680};
        for (U i=0;i<2;++i) {
            U it=0;
            Call(begin[kind]+16*i,{P(&it),P(&v)});
            Check(it==(i ? v.end:v.begin));
        }
        Observe(count);
        for (U i=0;i<count;++i) {
            if (!kind) Check(Call(0x583d50,{i,P(&v)})==At(i));
            Sample(kind,At(i),expected[i],false);
            Observe(Value(kind,At(i)));
        }
    }
};
static void References(U i) {
    using skirmish32::blueprints;
    using skirmish32::bpTypes;
    constexpr U make[]={0x587090,0x5873a0,0x5874b0,0x587560,0x587810,0x5878c0,0x587a90};
    auto& entry=blueprints[i];
    rules32::Rules rules(entry.slot);
    reftest::Text id;
    id.assign("id",2);
    auto obj=P(std::calloc(1,entry.size));
    Check(Call(entry.ctor,{0,P(&id)},{obj,P(&rules)})==obj);
    auto check=[&](U fn,U p) {
        U ref[2]{};
        Check(Call(fn,{p,0,0,0,P(ref)})==P(ref));
        Check(ref[0]==p && ref[1]==bpTypes[i]);
    };
    check(make[i],0);
    check(make[i],obj);
    if (i<4) check(make[0],obj);
    Call(Slot(obj,2),{0,obj},{1});
}
} // namespace abilityvec

int main(int argc,char** argv) {
    using namespace abilityvec;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    RegisterVectors();
    skirmish32::RegisterBlueprints();
    for (U i=0;i<7;++i) References(i);
    U n=argc>1 ? U(std::atoi(argv[1])):256;
    for (U i=0;i<8;++i) RunStorage<Storage>(n,i);
    skirmish32::EndBlueprints();
    EndVectors();
}
