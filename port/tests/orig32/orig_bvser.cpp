#include "bvser.h"
#include "../bvser_fixture.h"

using bvser32::Set;
using bvser32::Word;
using bvser32::Slot;
static U setType,vecType,indexed,uintType;

struct Helper {
    U vt,prev,next,id;
    static void __thiscall Init(Helper* h) {
        Check(h->prev==P(&h->prev) && h->next==h->prev);
        helpers=helpers*10+h->id;
    }
    explicit Helper(U value): id(value) {
        static U fn=P(reinterpret_cast<void*>(&Init));
        Call(0xb66120,{},{P(this)});
        vt=P(&fn);
    }
};
static void Register() {
    bvser32::Redirect();
    Helper first(1),removed(2),last(3);
    Call(0x401eb0,{P(&removed.prev)});
    Check(removed.prev==P(&removed.prev) && removed.next==removed.prev);
    Call(0xb661b0);
    Call(0xb661b0);
    // Additional emitted copies of the helper constructor and unlink paths.
    for (U path : {0u,1u,2u}) {
        U obj=Call(0x4020b0);
        Check(obj==0x18cae1c && Word(obj)==0x133a7f0);
        Check(Word(obj+12)==0x401150 && Word(obj+16)==0x401160);
        Check(Word(obj+4)!=obj+4 && Word(obj+8)!=obj+4);
        if (!path) Call(0x4011d0,{obj});
        else if (path==1) Call(0x402110,{obj+4});
        else Call(0x4011f0);
        Check(Word(obj+4)==obj+4 && Word(obj+8)==obj+4);
    }
    U rawIndexed=0;
    Call(0x4023c0,{P(&rawIndexed)});
    Check(rawIndexed==0x133a760);
    bvser32::Register();
    setType=bvser32::Lookup(0x151cb04);
    vecType=bvser32::Lookup(0x151cb2c);
    uintType=bvser32::Lookup(0x151cb20);
    Check(setType==0x18cae30 && vecType==0x1937638 && uintType);
    Check(Word(setType+8)==sizeof(Set) && Word(vecType+8)==16);
    indexed=Call(0x402020,{0,vecType});
    Check(indexed==vecType+0x64 && !Call(0x402020));
    Check(!Call(Slot(vecType,7),{0,vecType}) && !Call(Slot(setType,6),{0,setType}));
    U ref[2]{};
    Check(Call(0x402410,{},{P(ref),0})==P(ref));
    Check(!ref[0] && ref[1]==uintType);
    U cache[2]{~0u,0};
    Check(Call(0x4025b0,{0,P(cache)})==P(cache) && !cache[0]);
    Check(Call(0x4021c0)==uintType && Call(0x4021e0)==setType);
    Check(Call(0x402770)==vecType && Call(0x402790)==vecType);
    Call(0xb5ec70);
    Call(0xb5edb0);
    U type=bvser32::Lookup(0x151caa8);
    Check(type && Call(0x402800)==type && Call(0x402820)==type);
}
static void Finish() {
    Call(0x401140);
    Call(0x4011a0);
    Check(Word(0x18cae20)==0x18cae20 && Word(0x18cae24)==0x18cae20);
    U raw[25]{};
    for (U dtor : {0x401100u,0x4022b0u}) {
        Call(0xb5cb00,{0,P(raw)});
        raw[0]=0x133a7b8;
        Call(dtor,{0,0,0,0,P(raw)});
        Check(raw[0]==0x131f4a4);
    }
    for (U t : {setType,vecType}) {
        Check(Call(Slot(t,2),{0,t},{0})==t);
        Check(Word(t)==0x131f4a4);
    }
}
static void Metadata(bool initialized) {
    Check(bool(Word(setType+0x14))==initialized && bool(Word(setType+0x1c))==initialized);
    for (U t : {setType,vecType}) {
        U name=Call(Slot(t,3),{0,t});
        Check(name==Call(Slot(t,3),{0,t}));
        Check(Call(0xb5c9c0,{},{name})==t);
        Type(reinterpret_cast<const char*>(name),(Word(t+4)&0xffff)==0x101,Word(t+12),
             Call(Slot(t,6),{0,t}),Word(t+0x1c),Word(t+0x14));
    }
}
static bool Different(Set& a,Set& b) { return Call(0x401950,{P(&a),P(&b)})&0xff; }
static U Min(U a,U b) { return Call(0x402220,{a,b}); }
static U Max(U a,U b) { return Call(0x402250,{a,b}); }
static void Fill(U* start,U* end,U value) {
    Check(Call(0x4023f0,{0,P(end),P(&value)},{P(start)})==P(end));
}
static U& First(Set& s) { return s.first; }
static U& Pad(Set& s) { return s.unused; }
static U Size(Set& s) { return Call(Slot(indexed,1),{0,indexed},{P(s.Words())}); }
static U Capacity(Set& s) { return U(s.cap-s.start); }
static void Resize(Set& s,U n) { Call(Slot(indexed,2),{0,indexed},{P(s.Words()),n}); }
static U* Element(Set& s,U i) {
    U ref[2]{};
    Check(Call(Slot(indexed,0),{0,indexed},{P(ref),P(s.Words()),i})==P(ref));
    Check(ref[0]==P(s.start+i) && ref[1]==uintType);
    if (i==0) {
        U copy[2]{};
        Check(Call(0x402260,{ref[0],0,0,0,P(copy)})==P(copy));
        Check(copy[0]==ref[0] && copy[1]==uintType);
    }
    return reinterpret_cast<U*>(ref[0]);
}
static void Inspect(Set& s) {
    U n=Size(s);
    Call(0x402870,{0,indexed},{P(s.Words()),n+10});
    Call(Slot(indexed,3),{0,indexed},{P(s.Words()),0});
    Check(Size(s)==n);
    U ref[]{P(s.Words()),vecType};
    struct Text { U proxy; union { char small[16]; char* heap; }; U length,capacity; } text{};
    text.capacity=15;
    Call(Slot(vecType,4),{0,vecType},{P(&text),P(ref)});
    Lexical(std::string(text.capacity<16 ? text.small : text.heap,text.length),s.Words(),n);
    Call(0x4034a0,{0,P(&text)});
}
struct Writer : bvser32::Writer {
    using bvser32::Writer::Writer;
    void Write(Set& s,U route) {
        U a=P(this);
        if (!route) return bvser32::Writer::Write(setType,&s);
        if (route==1) Call(Word(setType+0x14),{},{a,P(&s),20,0});
        else if (route<4) Call(route==2 ? 0x402210 : 0x4023e0,{P(&s),0,0,0,0,a});
        else {
            if (route&1) Call(0x401010,{0,a,P(&s)});
            else Check(Call(0x4022a0,{0,P(&s),0,0,a})==a);
            if (route&2) Call(0x402730,{},{a,P(s.Words()),0});
            else Check(Call(0x4026c0,{0,0,0,0,0,a},{P(s.Words()),0})==a);
        }
    }
};
struct Reader : bvser32::Reader {
    using bvser32::Reader::Reader;
    void Read(Set& s,U route) {
        U a=P(this);
        if (!route) return bvser32::Reader::Read(setType,&s);
        if (route==1) Call(Word(setType+0x1c),{},{a,P(&s),20,0});
        else if (route<4) Call(route==2 ? 0x402200 : 0x4023d0,{a,P(&s)});
        else {
            if (route&1) Call(0x401000,{0,a,P(&s)});
            else Check(Call(0x402290,{0,P(&s),0,0,a})==a);
            if (route&2) Call(0x402700,{0,0,0,0,a},{P(s.Words()),0});
            else Check(Call(0x402680,{a},{P(s.Words()),0})==a);
        }
    }
};
#include "../bvser_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc>1 ? std::atoi(argv[1]) : 1000,"bvser_orig.tmp");
}
