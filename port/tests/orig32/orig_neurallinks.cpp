#include "neural_links.h"

namespace neurallinks {
using namespace netlinks32;
struct Lists {
    U names[3]{},vector[4]{};
    Lists() { Call(0x634e00,{0,0,0,0,P(names)}); }
    ~Lists() {
        Call(0x634dd0,{P(names)});
        Call(0xbbc8a0,{},{names[1]});
        if (vector[1]) Call(0xbbc8a0,{},{vector[1]});
    }
    void Resize(U n) { Call(Slot(idx,2),{0,idx},{P(vector),n}); }
    U& At(U k) {
        U ref[2]{};
        Call(Slot(idx,0),{0,idx},{P(ref),P(vector),k});
        Require(ref[0]==vector[1]+4*k && ref[1]==networkPtr);
        return Word(ref[0]);
    }
};

struct Original {
    neural::Network borrowed;
    static void Register() {
        netlinks32::Register();
        bptest::Describe(0x153fbd0,4);
        bptest::Describe(0x153fd08,12);
        bptest::Describe(0x1543378,16);
        Require(Call(0x63c3b0)==mapType);
        for (U t:{mapType,vectorType,networkPtr}) bptest::ReleaseType(t);
        neural::Network n;
        Pointer(n.p,true);
        Pointer(0,true);
        U raw[26]{};
        Call(0x637ab0,{P(raw)});
        Call(0x637ac0,{P(raw)});
        for (U k:{0,1,3,4}) Require(raw[18+k]==Word(networkPtr+0x48+4*k));
    }
    static void Finish() { netlinks32::Finish(); }
    void Write(FILE* f,U i) {
        Sample d{i};
        neural::Network n;
        neuralser::Sample{i}.Prepare(n,true);
        U p[]{0,borrowed.p,n.p},owner[2]{};
        Lists data;
        data.Resize(d.Size()+2);
        data.Resize(d.Size());
        for (U k=0;k<d.Size();++k) data.At(k)=p[d.Pick(k)];
        for (U k=d.Count();k;--k) Key(d.Key(k-1)).At(P(data.names))=p[d.Pick(k)];
        bptest::Lexical(mapType,P(data.names));
        bptest::Lexical(vectorType,P(data.vector));
        Writer a(f);
        cmdlist32::Bind(a,false,borrowed.p,net);
        if (i%3==0) Require(Call(0x63bf10,{0,0,0,0,0,P(&a)},{P(data.names),P(owner)})==P(&a));
        else if (i%3==1) Call(0x63c2e0,{},{P(&a),P(data.names),P(owner)});
        else a.Write(mapType,data.names);
        a.Write(vectorType,data.vector);
        Call(Slot(P(&a),8),{0,P(&a)},{3});
        for (U k:{0,1,2}) {
            Key key(d.Key(5));
            Call(Slot(P(&a),2),{0,P(&a)},{P(key.data)});
            U value=p[d.Pick(k)];
            if (k==0) Call(0x6394a0,{P(&value),P(owner),0,0,0,P(&a)});
            else if (k==1) Require(Call(0x6388b0,{P(&value),P(owner)},{P(&a)})==P(&a));
            else Require(Call(0x63aad0,{P(owner),value},{P(&a)})==P(&a));
        }
        for (U k:{0,1,2}) Require(Call(0x63aad0,{P(owner),p[d.Pick(k)]},{P(&a)})==P(&a));
        Require(Call(0x63bee0,{P(owner),n.p},{P(&a)})==P(&a));
    }
    void Read(FILE* f,U i) {
        Sample d{i};
        Lists data,dups;
        data.Resize(6);
        Key("old").At(P(data.names))=borrowed.p;
        Reader a(f);
        cmdlist32::Bind(a,true,borrowed.p,net);
        U owner[2]{},p[]{0,borrowed.p,0},tmp[3]{};
        if (i%3==0) Require(Call(0x63bcd0,{P(&a)},{P(data.names),P(owner)})==P(&a));
        else if (i%3==1) Call(0x63c2b0,{0,0,0,0,P(&a)},{P(data.names),P(owner)});
        else a.Read(mapType,data.names);
        a.Read(vectorType,data.vector);
        Call(0x633f20,{},{P(&a),P(dups.names),1,P(owner)});
        for (U k:{0,1,2}) {
            U out=P(tmp+k);
            if (!k) Call(0x639490,{P(owner),0,0,0,P(&a),out});
            else if (k==1) Require(Call(0x6388a0,{P(owner),P(&a),0,0,0,out})==P(&a));
            else Require(Call(0x63aa70,{P(owner),0,0,0,P(&a),out})==P(&a));
        }
        Require(Call(0x63bc60,{P(owner),0,0,0,0,P(&a)},{P(p+2)})==P(&a));
        Require(p[2] && p[2]!=borrowed.p && Word(p[2]+0x24)==1);
        Require(Call(Slot(idx,1),{0,idx},{P(data.vector)})==d.Size());
        for (U k=0;k<d.Size();++k) Require(data.At(k)==p[d.Pick(k)]);
        for (U k=0;k<d.Count();++k) Require(Key(d.Key(k)).At(P(data.names))==p[d.Pick(k+1)]);
        Require(data.names[2]==d.Count());
        Require(Key(d.Key(5)).At(P(dups.names))==p[d.Pick(0)] && dups.names[2]==1);
        for (U k=0;k<3;++k) Require(tmp[k]==p[d.Pick(k)]);
        Call(Word(net+0x50),{},{p[2]});
    }
};
} // namespace neurallinks
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<neurallinks::Original>(argc>1 ? std::atoi(argv[1]):512,"neurallinks32.tmp");
}