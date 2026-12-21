#include "neural_archive.h"

namespace neuralser {
using namespace net32;
struct Original {
    static void Register() {
        net32::Register();
        bptest::Describe(0x15432d4,0xa4);
        bptest::Describe(0x153facc,0x214);
        bptest::Describe(0x1543300,0x10);
        bptest::Describe(0x15433d8,4);
        Require(Call(0x66d080)==matrix && Call(0x668f00,{0,0x18d6f1c})==layer);
        Require(Call(0x668f80,{0,0x18d6f94})==net && (Word(layerPtr+0x60)&255));
        Require(Call(0x666810)==net);
        for (U j:{0,1,2,3}) {
            U data[26]{},q=P(data);
            Call(0xb5cb00,{0,q});
            if (!j) {
                Call(0x6676b0,{q});
                Require(data[3]==1);
            } else if (j==3) {
                Call(0x66d870,{q});
                Call(0x66d880,{q});
                for (U k:{0,1,3,4}) Require(data[18+k]==Word(layerPtr+0x48+4*k));
                Call(0x66d830,{q});
                Require(data[2]==4 && data[20]==0x66d860 && (data[24]&255));
            } else {
                if (j==1) Call(0x668f30,{q});
                else {
                    Call(0x669940,{q});
                    Call(0x669950,{q});
                }
                for (U k:{0,2,3,5}) Require(data[18+k]==Word(net+0x48+4*k));
                Call(0x668a30,{q});
                Require(data[3]==2);
            }
            Call(j?0x6689f0:0x667670,{0,0,0,0,q});
            Require(data[0]==0x131f4a4);
        }
        bptest::Constructors(net);
        for (U t:{net,layer,matrix,layerPtr}) bptest::ReleaseType(t);
        neural::Network n;
        bptest::CheckObject(n.p+0x28,layer);
        Pointer(n.p+0x28);
        Pointer(0);
        U m=n.p+0x38,idx=Call(Slot(matrix,6),{0,matrix}),ref[2]{};
        Call(Slot(idx,2),{0,idx},{m,7});
        Require(Call(Slot(idx,1),{0,idx},{m})==7);
        Call(Slot(idx,0),{0,idx},{P(ref),m,5});
        Require(ref[0]==Word(m+4)+80 && ref[1]==Lookup(0x153a134));
        Call(Slot(idx,2),{0,idx},{m,3});
        bptest::Lexical(matrix,m);
    }
    static void Finish() { net32::Finish(); }
    void Write(FILE* f,U i) {
        Sample d{i};
        neural::Network n;
        d.Prepare(n,true);
        U p=n.p,ref[2]{},owner[2]{};
        Word(p+0x24)=d.Counter();
        Writer a(f);
        Call(0x66b370,{},{P(&a),p+0x58,P(owner)});
        Call(0x66cfd0,{},{P(&a),p+0x38,P(owner)});
        switch (d.Mode()) {
        case 0: a.Write(net,reinterpret_cast<void*>(p)); break;
        case 1: Call(0x668a80,{},{P(&a),p,U(d.Version()),0}); break;
        case 2: for (U offset:{0x28,0xcc,0x170}) Call(0x6676d0,{},{P(&a),p+offset,1,0}); break;
        case 3: for (U offset:{0x28,0xcc,0x170}) Call(0x66d040,{},{P(&a),p+offset,P(owner)}); break;
        default:
            Call(0x63a6f0,{},{P(ref),p});
            Require(ref[0]==p && ref[1]==net);
            Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
            break;
        }
        for (U offset:{0x170,0x28,0xcc}) for (U slot:{0xa0,0x9c}) {
            Call(0x66d0a0,{},{P(ref),p+offset+slot});
            Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),1,P(owner)});
        }
    }
    void Read(FILE* f,U i) {
        Sample d{i};
        neural::Network n;
        if (!d.Fresh()) d.Prepare(n,false);
        U p=d.Owned()?0:n.p,owner[2]{};
        Reader a(f);
        Call(0x66b340,{0,0,0,0,P(&a)},{n.p+0x58,P(owner)});
        Require(Word(n.p+0x60)-Word(n.p+0x5c)==4*d.Inputs());
        Call(0x66cfa0,{0,0,0,0,P(&a)},{n.p+0x38,P(owner)});
        Require(Word(n.p+0x40)-Word(n.p+0x3c)==16*d.Inputs());
        switch (d.Mode()) {
        case 0: a.Read(net,reinterpret_cast<void*>(p)); break;
        case 1: Call(0x668a60,{},{P(&a),p,U(d.Version()),0}); break;
        case 2: for (U offset:{0x28,0xcc,0x170}) Call(0x6676c0,{},{P(&a),p+offset,1,0}); break;
        case 3: for (U offset:{0x28,0xcc,0x170}) Call(0x66d010,{0,0,0,0,P(&a)},{p+offset,P(owner)}); break;
        default: Require(Call(0x63bc60,{P(owner),0,0,0,0,P(&a)},{P(&p)})==P(&a)); break;
        }
        Require(p && Word(p+0x24)==d.LoadedCounter());
        for (U offset:{0x170,0x28,0xcc}) for (U slot:{0xa0,0x9c}) {
            U next=Call(0xb66610,{},{P(&a),P(owner)});
            Require(Word(next)==p+offset+slot && Word(next+4)==layerPtr);
        }
        if (d.Fresh()) {
            DumpRestored(p);
            // The x86 fields deliberately omit the rolling history, yet
            // CalculateErrors indexes it. Supply the missing storage only
            // in this oracle before continuing the original arithmetic.
            U t=Lookup(0x153a134),idx=Call(Slot(t,6),{0,t});
            for (U l:{p+0xcc,p+0x170}) {
                Require(Word(l+0x64)==Word(l+0x68));
                Call(Slot(idx,2),{0,idx},{l+0x60,Word(l+4)});
            }
            U old=n.p;
            n.p=p;
            d.Train(n,true);
            n.p=old;
            DumpRestored(p);
        } else {
            neural::DumpNetwork(p);
            d.Train(n,true);
            neural::DumpNetwork(p);
        }
        if (d.Owned()) Call(Word(net+0x50),{},{p});
    }
};
} // namespace neuralser
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<neuralser::Original>(argc>1 ? std::atoi(argv[1]):512,"neuralser32.tmp");
}