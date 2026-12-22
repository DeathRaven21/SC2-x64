#include "maui_frame.h"
#include "../mauihistogram_fixture.h"

namespace mauitest {
struct Original : FrameRoot {
    U child=0;
    U Vec() { return child+0x138; }
    U At(U index) { return Word(Vec()+4)+20*index; }
    void Direct() {
        U table[5]{},body[0x148/4]{};
        body[0x130/4]=0x13579bdf;
        body[0x134/4]=0x2468ace0;
        Global(table,"probe");
        Check(Call(0xecc480,{0,P(table)})==5);
        Release(table);
        U data[]{0x7f891234,0x7f800000},source[]{0xdeadbeef,0,P(data),P(data+2),P(data+2)},row[5]{};
        Check(Call(0x99c820,{P(source),0,0,0,P(row)})==P(row));
        Check(row[0]==source[0] && Word(row[2])==0x7fc91234 && Word(row[2]+4)==data[1]);
        Check(Call(0x99cd60,{P(source),0,0,0,P(row)})==P(row));
        Check(Word(row[2])==data[0]);
        Call(0x99cd90,{0,0,0,0,P(row)});
        Check(!row[2] && !row[3] && !row[4]);
        Global(table,"manual");
        Check(Call(0x99b4c0,{},{P(body),P(table),0})==P(body));
        Release(table);
        Check(body[0]==0x138f8bc && !body[0x3c/4]);
        Check(body[0x130/4]==0x13579bdf && body[0x134/4]==0x2468ace0);
        Call(0x99b360,{P(body),U(-42)});
        Call(0x99b370,{P(body),55});
        Check(body[0x130/4]==U(-42) && body[0x134/4]==55);
        Call(0x99b560,{0,0,0,0,P(body)});
    }
    void BindChild() {
        child=Call(0x983d70,{0,RootPtr(),RootPtr()});
        Check(child && Word(child)==0x138f8bc);
        U ref[2]{};
        Check(Call(0x99b340,{0,child},{P(ref)})==P(ref));
        Check(ref[0]==child && ref[1]==0x18eb7e0 && Call(0x99cb40,{},{P(ref)})==child);
    }
    void Add(Series& s) {
        U a[]{s.color,0,P(s.bits),P(s.bits+s.n),P(s.bits+16)};
        Call(0x99b5c0,{P(a)},{child});
    }
    void Insert(U i,Series& s) {
        U a[]{s.color,0,P(s.bits),P(s.bits+s.n),P(s.bits+16)},out=0;
        Check(Call(0x99c220,{0,0,0,0,0,Vec()},{P(&out),At(i),P(a)})==P(&out));
        Check(out==At(i));
    }
    void Alias(U index,U source) {
        U out=0;
        Check(Call(0x99c220,{0,0,0,0,0,Vec()},{P(&out),At(index),At(source)})==P(&out));
        Check(out==At(index));
    }
    void Erase(U first,U last) {
        U out=0;
        Check(Call(0x99c280,{0,0,0,0,0,Vec()},{P(&out),At(first),At(last)})==P(&out));
        Check(out==At(first));
    }
    void Clear() { Call(0x99b5e0,{child}); }
    void Snapshot(Summary& digest) {
        digest.Add(Word(child+0x130));digest.Add(Word(child+0x134));
        U n=Call(0x99c200,{Vec()});
        digest.Add(n);digest.Add(Call(0x99c1c0,{0,Vec()}));
        U first=0,last=0;
        Call(0x99c1e0,{P(&first),Vec()});
        Call(0x99c1f0,{P(&last),Vec()});
        Check(n<=32 && first==At(0) && last==At(n));
        Check(Call(0x99c7f0,{P(&last),0,P(&first)})==n);
        for (U i=0;i<n;++i) {
            U a=At(i),v=Word(a+8),end=Word(a+12);
            digest.Add(Word(a));digest.Add((end-v)/4);digest.Add((Word(a+16)-v)/4);
            Check((end-v)/4<=16);
            for (;v!=end;v+=4) digest.Add(Word(v));
        }
    }
    void Draw() {
        Call(0x99b620,{0,child},{0,0});
        dump=true;
        Call(0x99b630,{0,child});
        dump=false;
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace mauitest;
    PrepareFrame();
    Call(0x1086700);
    Call(0xb661b0);
    U type=bvser32::Lookup(0x156a5e8);
    Check(type==0x18eb7e0 && Word(type+8)==0x148);
    Check(Call(0x99b300)==type && Call(0x99b320)==type && Call(0x99c160)==type);
    Check(!std::strcmp(reinterpret_cast<char*>(Call(0x99b400)),"CMauiHistogram"));
    Check(Call(0x99c3c0)==0x0ccccccc && Call(0x99c840)==0x0ccccccc);
    U tmp[20]{};
    Check(Call(0x99b410,{0,P(tmp)},{0})==P(tmp) && tmp[0]==0x131f4a4);
    tmp[0]=0;
    Call(0x99b470,{0,0,0,0,P(tmp)});
    Check(tmp[0]==0x131f4a4);
    for (U fn:{0x10867a0,0x1086720,0x1086740,0x1086760,0x1086770,0x1086780,0x1086790}) Call(fn);
    int result=HistogramCases<Original>(argc,argv);
    Check(Call(0x99cb20)==0x1577e5c);
    Call(0x10b9720);
    FinishFrame();
    return result;
}
