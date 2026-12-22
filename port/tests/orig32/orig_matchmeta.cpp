#include "script_state.h"
#include "bvser.h"
#include "vector_unwind.h"
#include "../matchmeta_fixture.h"

namespace matchmeta {
using bvser32::Word;
struct Original {
    U owner=Call(0xabe930);
    Original() { Verify(owner && Call(0xabe930)==owner); }
    ~Original() {
        Call(0xabea70,{0,owner},{1});
        Word(0x18ca650)=0;
    }
    U Tree(U t) const {
        U p=Call(t==0?0xabf400:t==1?0xabf410:0xabf3f0,{owner});
        Verify(p==owner+4+12*t);
        return p;
    }
    U Head(U t) const { return Word(Tree(t)+4); }
    U Size(U t) const { return Word(Tree(t)+8); }
    bool In(U pool,const std::string& id) const {
        U key=P(id.c_str());
        return Call(pool?0xabf440:0xabf420,{owner,0,0,0,P(&key)})&255;
    }
    void Lookup(float rating) {
        U row[4]{0x111,0x222,0,0};
        if (rating<2000) Call(0xb92960,{0,0,0,0,0,P(row+2)},{P("previous name")});
        bool ok=Call(0xabf2b0,{owner,0,0,0,P(row)},{floats::Bits(rating)})&255;
        std::printf(" %u",U(ok));
        // The loaded object's trailing byte has no script field. Set it explicitly
        // to exercise copying the full record with a known value.
        row[3]=0x83;
        U copy[4]{};
        Verify(Call(0xabf3c0,{0,0,0,0,P(copy)},{P(row)})==P(copy));
        Verify((!row[2] || row[2]!=copy[2]) && copy[3]==0x83);
        Call(0xabf2a0,{P(row)});
        Show(copy[0],copy[1],reinterpret_cast<const char*>(copy[2]));
        Call(0xabf2a0,{P(copy)});
    }
    void Next(U t,U& p) const { Call(t==2?0xabfe40:0xac0ef0,{0,0,P(&p)}); }
    void Dump(U t) const {
        std::printf(" %u",Size(t));
        U count=0;
        for (U p=Word(Head(t));p!=Head(t);Next(t,p)) {
            Verify(++count<=Size(t));
            if (t<2) std::printf(" %s",reinterpret_cast<const char*>(Word(p+12)));
            else Show(Word(p+12),Word(p+16),reinterpret_cast<const char*>(Word(p+20)));
        }
        Verify(count==Size(t));
    }
    void Erase(U t,U first,U last) {
        U a=Word(Head(t)),b=a,out=0;
        for (U i=0;i<first;++i) Next(t,a);
        for (U i=0;i<last;++i) Next(t,b);
        Call(t==2?0xac0200:0xabfef0,{0,0,0,0,Tree(t),P(&out)},{a,b});
        Verify(out==b);
    }
};
} // namespace matchmeta

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    using namespace matchmeta;
    script32::Runtime runtime;
    bvser32::Redirect();
    vector32::Cleanup(0xac00e0,{0xac0161});
    vector32::Cleanup(0xac03c0,{0xac042d});
    script32::State state;
    Word(0x18ca654)=P(state.wrapper);
    Verify(!state.Run(setup));
    U count=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<count;++i) {
        Verify(!state.Run(Prepare(i).c_str()));
        Original original;
        Read(original,i);
        Verify(!state.Top());
    }
    Verify(!state.Run(("assert(imports=="+std::to_string(count)+")").c_str()));
    // The constructor's unwind path destroys each fully built tree separately.
    U scratch[10]{};
    Verify(!state.Run("prepare(13)"));
    Verify(Call(0xabeaf0,{},{P(scratch)})==P(scratch));
    for (auto slot:{7u,4u,1u}) {
        Verify(scratch[slot+1] && scratch[slot+2]);
        Call(slot==7?0xabeac0:0xabea90,{P(scratch+slot)});
        Verify(!scratch[slot+1] && !scratch[slot+2]);
    }
    Word(0x18ca654)=0;
}
