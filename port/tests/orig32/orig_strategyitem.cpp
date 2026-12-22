#include "strategy_item.h"

namespace strategyitem {
using namespace strategy32;
using namespace strategy32::items;
struct Original {
    condition32::Catalog spec;
    U brain=brain32archive::Create();
    ~Original() { Call(0x637f00,{},{brain}); }
    static void Register() {
        condition32::RegisterTasks();
        Call(0x1084de0);
        items::Register();
        bptest::Describe(0x1551c74,100);
        bptest::Describe(0x1566368,16);
        bptest::ReleaseType(groups);
    }
    static void Finish() {
        Require(!Word(Call(0x632a40)+0x24));
        items::Finish();
        Call(0x10b7e60);
        Call(0x10b7f20);
        condition32::FinishTasks();
    }
    template<class A> void Transfer(A& a,U& p,Plan d,bool read) {
        spec.Bind(a,read);
        cmdlist32::Bind(a,read,brain,brain32archive::type);
        U owner[2]{};
        switch (d.Mode()) {
        case 0:
            if (read) {
                U info=Call(0xb66610,{},{P(&a),P(owner)});
                Require(Word(info) && Word(info+4)==item);
                Word(info+16)=2;
                p=Word(info);
            } else {
                U ref[]{p,item};
                Call(0xb66e90,{0,0,0,0,0,P(&a)},{P(ref),2,P(owner)});
            }
            break;
        case 1:
            if (read) Call(0xb66560,{item,0,0,0,P(&a)},{p,0});
            else Call(0xb66df0,{P(&a),0,0,0,item},{p,0});
            break;
        case 2: Call(read?0x9481c0:0x9481d0,{},{P(&a),p,1,0}); break;
        case 3: Call(read?0x94b270:0x94b280,{p},{P(&a)}); break;
        case 4: Call(read?0x94bcd0:0x94bce0,{p},{P(&a)}); break;
        case 5: Call(read?0x94c770:0x94c850,{P(&a)},{p}); break;
        }
        if (read) {
            U bp=0;
            if (d.i&2) Require(Call(0x94cda0,{P(owner),P(&a),0,0,0,P(&bp)})==P(&a));
            else Require(Call(0x94d140,{P(owner),0,0,0,P(&a),P(&bp)})==P(&a));
            Require(bp==Word(p+0x48));
            List<Row> copy;
            copy.Resize(groups,2);
            copy.At(groups,row,1).Resize(row,1);
            if (d.i&1) Call(0x94cdb0,{P(&a)},{copy.Addr(),P(owner)});
            else Call(0x94d040,{0,0,0,0,P(&a)},{copy.Addr(),P(owner)});
            CheckGroups(copy,d);
            for (U j=0;j<d.Count();++j) {
                U slot=copy.words[1]+j*16,ref[2]{};
                Require(Call(0x94b4a0,{slot,0,0,0,P(ref)})==P(ref));
                Require(ref[0]==slot && ref[1]==row);
            }
            copy.Resize(groups,0);
        } else {
            if (d.i%3==0) Call(0x94cdf0,{p+0x48,P(owner)},{P(&a)});
            else if (d.i%3==1) Call(0x94d020,{p+0x48,P(owner),0,0,0,P(&a)});
            else Call(0x94d1a0,{P(owner),Word(p+0x48)},{P(&a)});
            if (d.i&1) Call(0x94ce20,{0,0,0,0,0,P(&a)},{p+0x4c,P(owner)});
            else Call(0x94d070,{},{P(&a),p+0x4c,P(owner)});
        }
    }
    void Write(FILE* f,U i) {
        U p=New(item);
        Fill(p,{i},brain,P(spec.bp));
        bptest::Lexical(groups,p+0x4c);
        {
            Writer a(f);
            Transfer(a,p,{i},false);
        }
        Delete(item,p);
    }
    void Read(FILE* f,U i) {
        U p=0;
        if (Plan{i}.Mode()) {
            p=New(item);
            Fill(p,{i+93},brain,P(spec.bp));
        }
        {
            Reader a(f);
            Transfer(a,p,{i},true);
        }
        CheckItem(p,{i},brain,P(spec.bp));
        Delete(item,p);
    }
};
} // namespace strategyitem
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<strategyitem::Original>(argc>1?std::atoi(argv[1]):512,"strategyitem32.tmp");
}
