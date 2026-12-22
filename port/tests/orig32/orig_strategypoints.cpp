#include "strategy_points.h"

namespace strategypoints {
using namespace strategy32;

struct Point { float x,y,z; };
struct Intel { U vtable,mRadar,mSonar,mLOS; Point mPosition; };
struct Eval { Point position; float priority,distance,threat; };
static U intel,eval,intels,evals;
template<class T> struct List {
    U words[4]{};
    U Addr() { return P(words); }
    U Index(U type) { return Call(Slot(type,6),{0,type}); }
    void Resize(U type,U n) {
        auto r=Index(type);
        Call(Slot(r,2),{0,r},{Addr(),n});
        CheckSize(type,n);
    }
    void CheckSize(U type,U n) {
        auto r=Index(type);
        Require(Call(Slot(r,1),{0,r},{Addr()})==n && words[2]-words[1]==sizeof(T)*n);
    }
    T& At(U type,U item,U i) {
        U ref[2]{},r=Index(type);
        Call(Slot(r,0),{0,r},{P(ref),Addr(),i});
        Require(ref[0]==words[1]+i*sizeof(T) && ref[1]==item);
        return *reinterpret_cast<T*>(ref[0]);
    }
    ~List() { if (words[1]) Call(0xbbc8a0,{},{words[1]}); }
};
struct Original {
    static void Register() {
        Redirect();
        for (U f:{0xb5d550,0xb5e800,0x1066fe0,0x1067000}) Call(f);
        RegisterPoints();
        intel=bptest::Describe(0x1567480,sizeof(Intel));
        eval=bptest::Describe(0x15674a8,sizeof(Eval));
        intels=bptest::Describe(0x1567578,16);
        evals=bptest::Describe(0x15676e8,16);
        Require(Call(0x969e40)==eval && Word(eval+0x1c)==0x967840 && Word(eval+0x14)==0x967850);
        for (U t:{eval,intels,evals}) bptest::ReleaseType(t);
        U scratch[27]{};
        Call(0x967830,{P(scratch)});
        Require(scratch[3]==1);
        Call(0xb5cb00,{0,P(scratch)});
        scratch[0]=Word(eval);
        Call(0x9677f0,{0,0,0,0,P(scratch)});
        Require(scratch[0]==0x131f4a4);
    }
    static void Finish() {
        FinishPoints();
        Call(0x10b8cf0);
        Call(0x10b8c90);
    }
    long payloadSize=0;
    void Write(FILE* file,U i) {
        Sample d{i};
        List<Intel> v;
        List<Eval> w;
        v.Resize(intels,5);
        w.Resize(evals,6);
        v.Resize(intels,d.IntelCount());
        w.Resize(evals,d.Count());
        for (U j=0;j<d.IntelCount();++j) d.FillIntel(v.At(intels,intel,j),j,true);
        for (U j=0;j<d.Count();++j) d.Fill(w.At(evals,eval,j),j,true);
        bptest::Lexical(intels,v.Addr());
        bptest::Lexical(evals,w.Addr());
        Writer a(file);
        a.Write(intels,&v);
        a.Write(evals,&w);
        Intel x{};
        Eval y{};
        Call(0x95f2b0,{P(&x)});
        d.FillIntel(x,45);
        d.Fill(y,47);
        U owner[2]{};
        Regs writer{};
        writer.edi=P(&a);
        if (i&1) Call(0x96c6b0,writer,{P(&x),P(owner)});
        else Call(0x96d140,{},{P(&a),P(&x),P(owner)});
        if (i%3==0) Call(0x96c740,writer,{P(&y),P(owner)});
        else if (i%3==1) Call(0x96d1b0,{},{P(&a),P(&y),P(owner)});
        else Call(0x970ff0,writer,{P(&y)});
        payloadSize=std::ftell(file);
    }
    void Read(FILE* file,U i) {
        Sample d{i};
        d.RestorePayload(file,payloadSize);
        List<Intel> v;
        List<Eval> w;
        v.Resize(intels,3);
        w.Resize(evals,2);
        Reader a(file);
        a.Read(intels,&v);
        a.Read(evals,&w);
        List<Intel> otherV;
        List<Eval> otherW;
        Call(0x96c6a0,{0,v.Addr(),otherV.Addr()});
        Call(0x96c730,{0,w.Addr(),otherW.Addr()});
        v.CheckSize(intels,0);
        w.CheckSize(evals,0);
        Call(0x96c6a0,{0,otherV.Addr(),v.Addr()});
        Call(0x96c730,{0,otherW.Addr(),w.Addr()});
        v.CheckSize(intels,d.IntelCount());
        w.CheckSize(evals,d.Count());
        for (U j=0;j<d.IntelCount();++j) {
            auto& value=v.At(intels,intel,j);
            bptest::CheckObject(P(&value),intel);
            d.CheckIntel(value,j,true);
        }
        for (U j=0;j<d.Count();++j) d.Check(w.At(evals,eval,j),j,true);
        Intel x{};
        Eval y{};
        Call(0x95f2b0,{P(&x)});
        U owner[2]{};
        Call(0x96c660,{P(&a)},{P(&x),P(owner)});
        if (i%3==0) Call(0x96c6f0,{P(&a)},{P(&y),P(owner)});
        else if (i%3==1) Call(0x96d180,{0,0,0,0,P(&a)},{P(&y),P(owner)});
        else Call(0x970f80,{P(&a),P(&y)});
        for (U p:{0u,P(&x)}) {
            U ref[2]{};
            Require(Call(0x96c500,{p,0,0,0,P(ref)})==P(ref));
            Require(ref[0]==p && ref[1]==intel);
        }
        for (U p:{0u,P(&y)}) {
            U ref[2]{};
            Require(Call(0x96c540,{p,0,0,0,P(ref)})==P(ref));
            Require(ref[0]==p && ref[1]==eval);
        }
        d.CheckIntel(x,45);
        d.Check(y,47);
    }
};
} // namespace strategypoints
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return simarmy::Cases<strategypoints::Original>(argc>1 ? std::atoi(argv[1]):512,"strategypoints32.tmp");
}
