#include "meshbp.h"
#include "blueprint_vector.h"
#include "../meshsort_fixture.h"

namespace abilityvec {
struct Ops {
    static U Type() { return mesh32::vectors[kind]; }
    static U Element() { return mesh32::types[kind]; }
    static U Stride() { return Word(Element()+8); }
    static void Text(U p,U code,U i,bool fill) {
        auto label=Label(code,i);
        if (fill) Call(0x405770,{0,p},{P(label.c_str()),U(label.size())});
        const auto& t=*reinterpret_cast<stats32::Text*>(p);
        Check(std::string(t.c_str(),t.size)==label);
    }
    static void Record(U which,U p,U code,bool fill) {
        if (which==0) {
            if (fill) { Word(p)=-code; Word(p+0x234)=code+5; }
            Check(Word(p)==-code && Word(p+0x234)==code+5);
            for (U i=0;i<20;++i) Text(p+4+28*i,code,i,fill);
            return;
        }
        if (which==1) {
            if (fill) { Word(p)=-code; Word(p+0x30)=code+6; }
            Check(Word(p)==-code && Word(p+0x30)==code+6);
            Text(p+4,code,0,fill);
        } else {
            Text(p,code,0,fill);
            auto& cutoff=*reinterpret_cast<float*>(p+0x1c);
            auto& immune=*reinterpret_cast<uint8_t*>(p+0x24);
            if (fill) {
                cutoff=code*.25f;
                Word(p+0x20)=code+7;
                immune=code%2;
            }
            Check(cutoff==code*.25f && Word(p+0x20)==code+7 && immune==code%2);
        }
        U vec=p+(which==1 ? 0x20 : 0x28);
        U type=mesh32::vectors[which-1];
        U index=Call(Slot(type,6),{0,type});
        if (fill) Call(Slot(index,2),{0,index},{vec,code%3});
        Check(Call(Slot(index,1),{0,index},{vec})==code%3);
        for (U i=0;i<code%3;++i)
            Record(which-1,Word(vec+4)+i*Word(mesh32::types[which-1]+8),code+i+1,fill);
    }
    static void Sample(U p,U code,bool fill) { Record(kind,p,code,fill); }
    static void Verify(const Vector&,U,U p) {
        U ref[2]{};
        Check(Call(0x5710c0+kind*0x30,{p,0,0,0,P(ref)})==P(ref));
        Check(ref[0]==p && ref[1]==Element());
    }
    static void Copy(Vector& dest,const Vector& src) {
        if (kind==1) Check(Call(0x570c80,{0,P(&src)},{P(&dest)})==P(&dest));
        else Check(Call(kind==0 ? 0x570500 : 0x572130,{},{P(&dest),P(&src)})==P(&dest));
        if (dest.begin==dest.end) return;
        if (!kind) {
            Check(Call(0x5716e0,{src.begin,dest.begin},{src.end})==dest.end);
            Check(Call(0x571470,{src.end,dest.end},{src.begin})==dest.begin);
            Call(0x571440,{src.begin,dest.begin},{dest.begin+Stride()});
        } else {
            Check(Call(kind==1 ? 0x571710 : 0x571740,{},{src.begin,src.end,dest.begin})==dest.end);
            Check(Call(kind==1 ? 0x571580 : 0x5717b0,{},{src.begin,src.end,dest.end})==dest.begin);
            if (kind==1) Call(0x573030,{dest.begin},{dest.begin+Stride(),src.begin});
            else Call(0x5732c0,{dest.begin,0,0,0,0,src.begin},{dest.begin+Stride()});
        }
    }
    static void Assign(Vector& dest,const Vector& src) {
        if (!kind) Check(Call(0x571e60,{0,0,0,0,P(&dest)},{P(&src)})==P(&dest));
        else Check(Call(kind==1 ? 0x571fd0 : 0x572210,{P(&dest)},{P(&src)})==P(&dest));
    }
    static void Swap(Vector& a,Vector& b) {
        if (!kind) Call(0x5718f0,{0,P(&a),P(&b)});
        else {
            const U methods[][2]{{0,0},{0x571260,0x571960},{0x571330,0x5719b0}};
            Call(methods[kind][trial%4==1],{P(&a),0,P(&b)});
        }
    }
    static void Reserve(Vector& v,U n) {
        if (!kind) Call(0x56f180,{},{P(&v),n});
        else Call(kind==1 ? 0x56f7a0 : 0x56fd90,{0,P(&v)},{n});
        Check(v.cap-v.begin>=n*Stride());
    }
    static void Destroy(Vector& v) {
        if (!kind) Call(0x56db20,{P(&v)});
        else {
            if (trial%3==0) Call(kind==1 ? 0x5723b0 : 0x5723f0,{P(&v)});
            U method=kind==1 ? (trial%2 ? 0x56dc30 : 0x56e7a0) : (trial%2 ? 0x56dd70 : 0x56e8f0);
            Call(method,{0,0,0,0,P(&v)});
        }
        Check(!v.begin && !v.end && !v.cap);
    }
    static void Drop(U p,int pass) {
        U methods[]{0x56d4b0,pass%2 ? 0x573810u : 0x56d480u,0x56f130};
        Call(methods[kind],{0,0,0,0,p});
    }
    static void Placement(U src,U code) {
        for (int pass=0;pass<(kind==1 ? 4 : 3);++pass) {
            U raw[0x238/4]{};
            U p=P(raw);
            U place[][3]{{0x573760,0x5737c0,0x573840},{0x574110,0x574170,0x5741f0}};
            if (pass<2) Call(place[pass][kind],{0,0,0,0,0,src},{p});
            else {
                U copy[]{0x571410,pass==2 ? 0x571540u : 0x5714f0u,0x571770};
                Check(Call(copy[kind],{0,0,p},{src,src+Stride()})==p+Stride());
            }
            Sample(p,code,false);
            Drop(p,pass);
        }
    }
    static void Defaults() {
        U raw[0x238/4]{};
        if (kind==0) Call(0x56be20,{P(raw)});
        else Call(kind==1 ? 0x56bf70 : 0x56bfc0,{},{P(raw)});
        Check(!raw[0]);
        if (kind==2) Check(*reinterpret_cast<float*>(raw+7)==1000);
        else Check(raw[7]==15);
        Drop(P(raw),0);
        Check((Call(0x573310,{0,0x75000000})&255)==0x75);
    }
};
struct SortOps {
    Vector data;
    explicit SortOps(U n) {
        U index=Call(Slot(Ops::Type(),6),{0,Ops::Type()});
        Call(Slot(index,2),{0,index},{P(&data),n});
    }
    ~SortOps() { Ops::Destroy(data); }
    U At(U i) const { return data.begin+i*Ops::Stride(); }
    void Set(U i,int key,const std::string& label) {
        Word(At(i))=U(key);
        Call(0x405770,{0,At(i)+4},{P(label.data()),U(label.size())});
    }
    void Sort(int budget,bool pop) {
        U pred=kind ? 0x56d160 : 0x56d0a0;
        if (!pop) Call(kind ? 0x572560 : 0x572410,{},{data.begin,data.end,U(budget),pred});
        else {
            Call(kind ? 0x574860 : 0x574520,{},{data.begin,data.end,pred});
            Call(kind ? 0x575800 : 0x575630,{pred},{data.begin,data.end});
        }
    }
    void Print(U j) {
        const auto& name=*reinterpret_cast<stats32::Text*>(At(j)+4);
        Check(name.size>=20 && name.size<=21);
        std::printf("%d:%s ",int(Word(At(j))),name.c_str()+19);
    }
};
}
int main(int argc,char** argv) {
    using namespace abilityvec;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    mesh32::SetupTypes();
    U n=argc>1 ? unsigned(std::atoi(argv[1])) : 192;
    for (U k=0;k<3;++k) {
        kind=k;
        Ops::Defaults();
        if (k<2) SortCases<SortOps>(n/2);
        Cases<Driver<Ops>>(n,"meshvec32.tmp",k);
    }
    mesh32::ShutdownTypes();
}
