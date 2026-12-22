#include "condition_item_archive.h"

namespace conditionitem {
using namespace condition32;
inline void Pointer(U p) {
    U type=item;
    U slot=0,ref[2]{},target[2]{},temp[2]{};
    Call(0x92daf0,{},{P(ref),P(&p)});
    U idx=Call(Slot(ptr,7),{0,ptr});
    Require(idx && Call(Slot(ptr,6),{0,ptr})==idx);
    Require(ref[0]==P(&p) && ref[1]==ptr && Call(0x92df50,{},{P(ref)})==P(&p));
    reftest::Text text;
    Call(Slot(ptr,4),{0,ptr},{P(&text),P(ref)});
    std::string s(reftest::Data(text),text.size);
    Require(p ? s.front()=='[' && s.back()==']':s=="NULL");
    Require(Call(Slot(idx,1),{0,idx},{P(&p)})==U(!!p));
    Call(Slot(idx,0),{0,idx},{P(target),P(&p),0});
    Require(target[0]==p && target[1]==type);
    Call(0x92d2c0,{p,0,0,0,P(temp)});
    Require(temp[0]==p && temp[1]==type);
    U source[]{p,type,0,0,1};
    Call(Slot(idx,3),{0,idx},{P(&slot),P(source)});
    Require(slot==p);
    source[1]=blueprint;
    Call(Slot(idx,3),{0,idx},{P(&slot),P(source)});
    Require(!slot);
    Call(0x92cbb0,{},{P(temp)});
    Require(temp[0] && temp[1]==ptr);
    Call(0x92cb70,{},{temp[0]});
    Call(0x92cbf0,{},{P(temp),P(ref)});
    Require(Word(temp[0])==p && temp[1]==ptr);
    Call(0x92cb70,{},{temp[0]});
    slot=~0u;
    Call(0x92cc80,{},{P(temp),P(&slot)});
    Require(temp[0]==P(&slot) && temp[1]==ptr && slot==~0u);
    Call(0x92ccb0,{},{P(temp),P(&slot),P(ref)});
    Require(temp[0]==P(&slot) && temp[1]==ptr && slot==p);
}

struct Vector {
    U v[4]{};
    Vector() { Call(0x92b3d0,{P(v)}); }
    ~Vector() { Call(0x92b3e0,{0,0,0,0,P(v)}); }
    U Size() {
        U n=Call(Slot(indexed,1),{0,indexed},{P(v)});
        Require(Call(0x92b410,{0,P(v)})==n && n<=Call(0x92b980,{P(v)}));
        return n;
    }
    void Resize(U n) { Call(Slot(indexed,2),{0,indexed},{P(v),n}); }
    U& At(U n) {
        U r[2]{};
        Call(Slot(indexed,0),{0,indexed},{P(r),P(v),n});
        Require(r[1]==ptr && r[0]==Call(0x92b420,{P(v),0,n}));
        return Word(r[0]);
    }
};
struct Original {
    Catalog catalog;
    static void Register() {
        RegisterItems();
        Require(Call(0x9277f0)==item && Call(0x92b480)==item && Call(0x92ebf0)==blueprint);
        bptest::Describe(0x1564850,0x118);
        bptest::Describe(0x1564874,4);
        bptest::Describe(0x1564898,16);
        bptest::Constructors(item);
        for (U f:{item,ptr,links}) bptest::ReleaseType(f);
        U t[26]{};
        Call(0xb5cb00,{0,P(t)});
        t[0]=Word(item);
        for (U init:{0x92b2f0,0x92b8f0,0x92bdf0,0x92be00}) Call(init,{P(t)});
        for (U n:{0,2,3,5}) Require(t[18+n]==Word(item+0x48+4*n));
        Call(0x92cb80,{P(t)});
        Call(0x92cb90,{P(t)});
        for (U n:{0,1,3,4}) Require(t[18+n]==Word(ptr+0x48+4*n));
        Call(0x92b2b0,{0,0,0,0,P(t)});
        Item obj;
        Pointer(obj.p);
        Pointer(0);
    }
    static void Finish() { FinishItems(); }
    void Write(FILE* f,U i) {
        Entry d{i};
        Item local,owned;
        catalog.Fill(local.p,d);
        catalog.Fill(owned.p,Entry{i+13});
        U owner[2]{},p[]{0,local.p,owned.p},ref[2]{},bp=Word(local.p+0x10c);
        Call(0x92ebe0,{bp,0,0,0,P(ref)});
        Require(ref[0]==bp && ref[1]==blueprint && Call(0x92eba0,{},{P(ref)})==bp);
        Call(0x92dd80,{},{P(ref),local.p});
        Require(ref[0]==local.p && ref[1]==item && Call(0x92e6a0,{},{P(ref)})==local.p);
        Vector list;
        list.Resize(d.Count()+5);
        list.Resize(d.Count());
        for (U n=0;n<d.Count();++n) list.At(n)=p[d.Pick(n)];
        bptest::Lexical(links,P(list.v));
        Writer a(f);
        catalog.Bind(a,false);
        cmdlist32::Bind(a,false,local.p,item);
        switch (i%4) {
        case 0: a.Write(item,reinterpret_cast<void*>(local.p)); break;
        case 1: Call(0x92b330,{},{P(&a),local.p,1,0}); break;
        case 2: Call(0x92dae0,{local.p},{P(&a)}); break;
        default: Call(0x92e510,{P(&a)},{local.p}); break;
        }
        Require(Call(0x92e830,{P(owner),owned.p},{P(&a)})==P(&a));
        a.Write(links,list.v);
        U slot=p[d.Pick(4)];
        if (i&1) Call(0x92e000,{P(owner),slot},{P(&a)});
        else Call(0x92d650,{P(&slot),P(owner),0,0,0,P(&a)});
        if (i%3==0) Call(0x92eb70,{bp,P(&a)},{P(owner)});
        else if (i%3==1) Call(0x92e8b0,{P(&bp),P(&a)},{P(owner)});
        else Call(0x92ea40,{P(&bp),0,0,0,0,P(&a)},{P(owner)});
    }
    void Read(FILE* f,U i) {
        Entry d{i};
        Item local;
        Vector list;
        U owner[2]{},owned=0,slot=0,bp=0;
        Reader a(f);
        catalog.Bind(a,true);
        cmdlist32::Bind(a,true,local.p,item);
        switch (i%4) {
        case 0: a.Read(item,reinterpret_cast<void*>(local.p)); break;
        case 1: Call(0x92b320,{},{P(&a),local.p,1,0}); break;
        case 2: Call(0x92dad0,{local.p},{P(&a)}); break;
        default: Call(0x92e440,{P(&a)},{local.p}); break;
        }
        Call(0x92e780,{P(owner),0,0,0,0,P(&a)},{P(&owned)});
        catalog.Check(local.p,d);
        catalog.Check(owned,Entry{i+13});
        U p[]{0,local.p,owned};
        list.Resize(6);
        a.Read(links,list.v);
        Require(list.Size()==d.Count());
        for (U n=0;n<d.Count();++n) Require(list.At(n)==p[d.Pick(n)]);
        if (i%3==0) Require(Call(0x92cef0,{P(owner),P(&a),0,0,0,P(&slot)})==P(&a));
        else Call(i&1?0x92dfa0:0x92d640,{P(owner),0,0,0,P(&a),P(&slot)});
        Call(i%3==0?0x92eb10:i%3==1?0x92e8a0:0x92ea30,{P(owner),P(&a),0,0,P(&a),P(&bp)});
        Require(slot==p[d.Pick(4)] && bp==Word(local.p+0x10c));
        Call(0x92c500,{},{owned});
    }
};
} // namespace conditionitem
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<conditionitem::Original>(argc>1 ? std::atoi(argv[1]):512,"conditionitem32.tmp");
}
