#include "blueprint_types.h"
#include "../curveinfo_fixture.h"

namespace curveinfo {
using namespace bptest;
static U points,keys,runtime,curve,key,point;
static void __cdecl LoadKey(U a,U p,U version,U owner) {
    Call(Word(point+28),{},{a,p+4,version,owner});
}
static void __cdecl SaveKey(U a,U p,U version,U owner) {
    Call(Word(point+20),{},{a,p+4,version,owner});
}
void Setup() {
    blueprint32::Register();
    for (U f:{0x1066f80,0x1066fa0,0x1066fe0,0x1067000,
              0x1068c90,0x1068cb0,0x1068cf0,0x1068d10,0x1068d30,0x1068d50}) Call(f);
    point=Lookup(0x152e0f8);
    Describe(0x1536e10,0x30);
    curve=Describe(0x15364e4,0x18);
    key=Describe(0x1536e30,0x10);
    points=Describe(0x1536e54,0x10);
    keys=Describe(0x1536e88,0x10);
    Call(0xb661b0);
    runtime=Describe(0x1536e10,0x30);
    Constructors(curve);
    Constructors(key);
    U words[8]{};
    for (U i=0;i<8;++i) Check(Call(0x569ba0,{0,P(words)},{i})==P(words+i));
    Check(!Word(key+28) && !Word(key+20));
    Word(key+28)=P(reinterpret_cast<void*>(LoadKey));
    Word(key+20)=P(reinterpret_cast<void*>(SaveKey));
}

struct Container {
    U author[6]{},active[12]{};
    U type,vector,element,obj,data,index;
    bool raw;
    explicit Container(unsigned mode) : raw(mode<2) {
        Call(0x55ba40,{},{P(author)});
        Call(0x73f520,{0,P(active)});
        vector=raw ? points : keys;
        type=raw ? runtime : keys;
        element=raw ? point : key;
        data=raw ? P(active+4) : P(author+2);
        obj=raw ? P(active) : data;
        index=Call(Slot(vector,6),{0,vector});
        Check(index==vector+100);
        Resize(5); Resize(3);
    }
    ~Container() {
        Call(0x73f540,{0,P(active)});
        Call(0x55bad0,{},{P(author)});
    }
    void Resize(unsigned count) {
        Call(Slot(index,2),{0,index},{data,count});
        Check(Call(Slot(index,1),{0,index},{data})==count);
    }
    U At(unsigned i) {
        U ref[2]{},copy[2]{};
        Call(Slot(index,0),{0,index},{P(ref),data,i});
        Check(ref[1]==element);
        Call(raw ? 0x569d50 : 0x569d80,{ref[0],0,0,0,P(copy)});
        Check(copy[0]==ref[0] && copy[1]==ref[1]);
        return ref[0];
    }
    void Fill(const Batch& b) {
        std::memcpy(active,b.bounds,sizeof b.bounds);
        Resize(unsigned(b.keys.size()));
        for (unsigned i=0;i<b.keys.size();++i)
            std::memcpy(reinterpret_cast<void*>(At(i)+(raw ? 0 : 4)),&b.keys[i],sizeof(Vector));
    }
    void Print() {
        if (raw) {
            for (auto j:{0,2}) {
                U pair[]{active[j],active[j+1]};
                floats::Print(pair);
            }
            for (auto p=active[4];p!=active[5];p+=12)
                floats::Print(*reinterpret_cast<Vector*>(p));
        } else {
            U copy[4]{};
            Call(0x56a320,{0,data},{P(copy)});
            U assigned[4]{},fill[]{0x1352668,floats::Bits(2),0,floats::Bits(-1)};
            Call(0x56a3c0,{},{P(assigned),P(copy)});
            Call(0x569210,{0,P(assigned)},{40});
            Call(0x5696c0,{},{P(assigned),assigned[1],2,P(fill)});
            Call(0x5696c0,{},{P(assigned),assigned[2]-16,3,P(fill)});
            for (auto p=assigned[1];p!=assigned[2];p+=16)
                floats::Print(*reinterpret_cast<Vector*>(p+4));
            Call(0x56a3c0,{},{P(assigned),P(copy)});
            Check((assigned[2]-assigned[1])==(copy[2]-copy[1]));
            Call(0x55e2c0,{},{P(assigned)});
            Call(0x55e2c0,{},{P(copy)});
        }
    }
};
void Save(FILE* f,const Batch& b,unsigned mode) {
    Container c(mode);
    c.Fill(b);
    Lexical(c.vector,c.data);
    bvser32::Writer out(f);
    if (mode&1) Call(Word(c.type+20),{},{P(&out),c.obj,0,0});
    else out.Write(c.type,reinterpret_cast<void*>(c.obj));
}
void Read(FILE* f,unsigned mode) {
    Container c(mode);
    bvser32::Reader in(f);
    if (mode&1) Call(Word(c.type+28),{},{P(&in),c.obj,0,0});
    else in.Read(c.type,reinterpret_cast<void*>(c.obj));
    c.Print();
}
void Finish() {
    for (U t:{runtime,curve,key,points,keys}) ReleaseType(t);
    for (U f:{0x109f1c0,0x109f160,0x109f130,0x109f100,0x109f0a0,0x109f040,0x109f010,0x109efb0}) Call(f);
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return curveinfo::Run(argc,argv,"curveinfo32.tmp");
}
