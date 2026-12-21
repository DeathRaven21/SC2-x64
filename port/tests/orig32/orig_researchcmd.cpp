#include "blueprint_types.h"
#include "../researchcmd_fixture.h"

namespace research {
using bvser32::Word;
using bvser32::Slot;
using bvser32::Lookup;
static U sync,kind,id,constant,variable;

struct Original {
    U s[2],c[3],v[3];
    static void Init() {
        bvser32::Redirect();
        for (U f:{0x106c0e0,0x106c100,0x106c140,0x106c160,0x106c1a0,0x106c1e0,0x106c200,
                  0x106c220,0x106c260,0x106c280,0xb661b0}) Call(f);
        sync=bptest::Describe(0x153f458,8);
        kind=bptest::Describe(0x153f480,4);
        id=bptest::Describe(0x153f4ac,4);
        constant=bptest::Describe(0x153f4d0,12);
        variable=bptest::Describe(0x153f504,12);
        std::printf("%s",reinterpret_cast<char*>(Word(kind+0x64)));
        for (U p=Word(kind+0x6c);p!=Word(kind+0x70);p+=8)
            std::printf(" %u=%s",Word(p),reinterpret_cast<char*>(Word(p+4)));
        std::puts("");
        for (U t:{sync,id,constant,variable}) bptest::ReleaseType(t);
        U temp[30]{};
        Call(0x41f430,{},{P(temp)});
        temp[0]=Word(kind);
        Call(Slot(kind,2),{0,P(temp)},{0});
        Check(temp[0]==0x131f4a4);
    }
    void Setup(const Values& values) {
        U stack[]{~0u,~0u};
        U base[2]{},copy[2]{},placed[2]{},absent[2]{};
        Call(Word(sync+0x48),{},{P(base)});
        Check(base[0] && base[1]==sync && !Word(base[0]) && !Word(base[0]+4));
        Call(Word(sync+0x54),{},{P(placed),P(stack)});
        Check(placed[0]==P(stack) && placed[1]==sync && !stack[0] && !stack[1]);
        Call(Word(sync+0x5c),{},{P(stack)});
        Word(base[0])=values.a;
        Word(base[0]+4)=values.b;
        Call(Word(sync+0x4c),{},{P(copy),P(base)});
        Call(Word(sync+0x58),{},{P(placed),P(s),P(copy)});
        Call(Word(sync+0x58),{},{P(absent),0,P(copy)});
        Check(!absent[0] && absent[1]==sync && copy[1]==sync && placed[1]==sync);
        Check(copy[0]!=base[0] && placed[0]==P(s) && !std::memcmp(s,reinterpret_cast<void*>(base[0]),8));
        Call(Word(sync+0x50),{},{base[0]});
        Call(Word(sync+0x50),{},{copy[0]});
        U cmd[5]{};
        Call(0x629850,{P(cmd),values.a},{values.b});
        Print(cmd);
        Call(0x629bf0,{P(v)});
        Print(v);
        cmd[0]=values.id;
        cmd[1]=values.status;
        cmd[4]=values.kind;
        Call(0x6299d0,{P(c),P(cmd)});
        Call(0x629c00,{P(v),P(cmd)});
        Print(c); Print(v);
        v[2]=values.extra;
    }
    void Save(FILE* file) {
        bvser32::Writer a(file);
        a.Write(sync,s);
        if (trial%4==0) {
            a.Write(constant,c);
            a.Write(variable,v);
        } else if (trial%4==1) {
            Call(Word(constant+20),{},{P(&a),P(c),U(Version()),0});
            Call(Word(variable+20),{},{P(&a),P(v),U(Version()),0});
        } else {
            Call(0x62a630,{0,0,0,0,0,P(&a)},{P(c),U(Version())});
            Call(0x62a700,{0,0,0,0,0,P(&a)},{P(v)});
        }
        Call(0x62a7c0,{0,0,0,0,0,P(&a)},{P(c),0});
        Call(0x62a840,{0,0,0,0,0,P(&a)},{P(v+1),0});
    }
    void Read(FILE* file,const Values& values) {
        std::memset(s,0x42,sizeof s);
        std::memset(c,0x42,sizeof c);
        std::memset(v,0x42,sizeof v);
        bvser32::Reader a(file);
        a.Read(sync,s);
        if (trial%4==0) {
            a.Read(constant,c);
            a.Read(variable,v);
        } else if (trial%4==1) {
            Call(Word(constant+28),{},{P(&a),P(c),U(Version()),0});
            Call(Word(variable+28),{},{P(&a),P(v),U(Version()),0});
        } else {
            Call(0x62a5c0,{P(&a),P(c)},{U(Version())});
            Call(0x62a6a0,{P(&a),P(v)});
        }
        U aux[2]{};
        Call(0x62a780,{P(&a)},{P(aux),0});
        Call(0x62a800,{P(&a)},{P(aux+1),0});
        Check(aux[0]==values.id && aux[1]==values.kind);
        Check(s[0]==values.a && s[1]==values.b);
        Check(c[0]==((trial%4 && Version()<1) ? values.id : 0x42424242));
        Print(s); Print(c); Print(v); Print(aux);
    }
};
} // namespace research
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return research::Cases<research::Original>(argc,argv,"research32.tmp");
}
