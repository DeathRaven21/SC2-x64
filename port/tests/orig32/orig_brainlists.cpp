#include "brain_lists.h"

namespace brainlists {
using namespace brainlists32;

struct Lists {
    U list[4]{},map[3]{};
    Lists() { Call(0x6357b0,{0,0,0,0,P(map)}); }
    ~Lists() {
        if (list[1]) Call(0xbbc8a0,{},{list[1]});
        Call(0x635780,{P(map)});
        Call(0xbbc8a0,{},{map[1]});
    }
};

struct Original {
    References refs;
    static void Register() {
        brainlists32::Register();
        bptest::Describe(0x153fbf8,16);
        bptest::Describe(0x153fc50,12);
        Require(Call(0x63c370)==points && Call(0x63c390)==sites);
        Require(Word(points+20)==0x633ac0 && Word(points+28)==0x633960);
    }
    static void Finish() {
        bptest::ReleaseType(points);
        Call(0x10a5000);
        brainlists32::Finish();
    }
    void Write(FILE* file,U i) {
        Sample d{i};
        Lists data;
        refs.Fill(P(data.list),P(data.map),d);
        bptest::Lexical(points,P(data.list));
        Writer a(file);
        refs.Bind(a,false);
        U owner[2]{};
        if (i%3==0) {
            Require(Call(0x63bd70,{0,0,0,0,0,P(&a)},{P(data.list),P(owner)})==P(&a));
            Require(Call(0x63bdb0,{0,0,0,0,0,P(&a)},{P(data.map),P(owner)})==P(&a));
        } else if (i%3==1) {
            Call(0x63c170,{},{P(&a),P(data.list),P(owner)});
            Call(0x63c1e0,{},{P(&a),P(data.map),P(owner)});
        } else {
            a.Write(points,data.list);
            a.Write(sites,data.map);
        }
        References::Pair pair(refs,d,i%11);
        U pos[6]{platoon32archive::Raw(d.Axis(i,0)),0,0,0,0,0};
        Call(0x639370,{},{P(&a),P(pos),P(owner)});
        Call(0x6393e0,{},{P(&a),P(&pair),P(owner)});
        Call(0x639450,{},{P(&a),P(pair.unit),P(owner)});
    }
    void Read(FILE* file,U i) {
        Sample d{i};
        Lists data;
        Call(Slot(indexed,2),{0,indexed},{P(data.list),11});
        Reader a(file);
        refs.Bind(a,true);
        U owner[2]{};
        if (i%3==0) {
            Require(Call(0x63ba40,{P(&a)},{P(data.list),P(owner)})==P(&a));
            Require(Call(0x63ba80,{P(&a)},{P(data.map),P(owner)})==P(&a));
        } else if (i%3==1) {
            Call(0x63c140,{0,0,0,0,P(&a)},{P(data.list),P(owner)});
            Call(0x63c1b0,{0,0,0,0,P(&a)},{P(data.map),P(owner)});
        } else {
            a.Read(points,data.list);
            a.Read(sites,data.map);
        }
        References::Pair pair(refs,d,0);
        U pos[6]{};
        Call(0x639340,{0,0,0,0,P(&a)},{P(pos),P(owner)});
        Call(0x6393b0,{0,0,0,0,P(&a)},{P(&pair),P(owner)});
        Call(0x639420,{0,0,0,0,P(&a)},{P(pair.unit),P(owner)});
        Require(pos[0]==platoon32archive::Raw(d.Axis(i,0)));
        refs.CheckPair(P(&pair),d,i%11);
        refs.Verify(P(data.list),P(data.map),d);
    }
};
} // namespace brainlists

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<brainlists::Original>(argc>1 ? std::atoi(argv[1]):512,"brainlists32.tmp");
}