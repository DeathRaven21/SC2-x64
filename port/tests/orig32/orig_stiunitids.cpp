#include "sti_unit_ids.h"

namespace unitids {
struct List : Ids {
    explicit List(U i) {
        if (i==0) Call(0x61df40,{P(this),P(inlineIds)});
        if (i==1) Call(0x68cbf0,{P(this)});
        if (i==2) Call(0x68cc50,{},{P(this)});
        Check(!Size() && Capacity()==8 && original==inlineIds);
    }
    List(const List& v) {
        Check(Call(0x61e430,{0,0,P(&v)},{P(this)})==P(this));
        Check(begin!=v.begin && Size()==v.Size());
    }
    ~List() { Reset(0); }
    void Clear() { Call(0x68cc10,{0,0,0,0,P(this)}); }
    void Assign(List& other) { Check(Call(0x61e420,{P(&other),0,0,0,P(this)})==P(this)); }
    void Erase(U at,U count) { Call(0x61e320,{P(begin+at),P(begin+at+count),0,0,0,P(this)}); }
    void Append(const Source& src) {
        struct Target { U data[16],id; } targets[8]{};
        struct Link { U owner,next; } links[44]{};
        for (U i=0;i<8;++i) targets[i].id=src.id[i];
        for (U i=0;i<44;++i) {
            int k=src.picks[i];
            links[i].owner=k>=0 ? P(&targets[k])+4 : k==-1 ? 0 : 4;
        }
        U input[]{0,P(links),P(links+44),P(links+44)};
        Call(0x79f150,{0,0,0,0,0,P(this)},{P(input)});
    }
    void Helpers() {
        Check(Call(0x61e290,{P(this)})==P(begin));
        Check(Call(0x61e2a0,{P(this)})==P(end));
        Check(Call(0x61e2b0,{P(this)})==P(begin));
        Check(Call(0x61e350,{P(this)})==P(end));
        U copy[128]{};
        Check(Size()<=128);
        U dest=P(copy),stop=P(copy+Size());
        for (U f:{0x61e070,0x61e0d0}) Check(Call(f,{stop,P(end)},{P(begin)})==dest);
        for (U f:{0x61e0a0,0x61e100}) Check(Call(f,{0,P(end),P(begin)},{stop})==dest);
        for (U f:{0x61e230,0x61e2c0}) Check(Call(f,{dest,0,P(end)},{P(begin)})==stop);
        for (U f:{0x61e270,0x61e300}) Check(Call(f,{0,P(begin),P(end)},{dest})==stop);
        Check(std::equal(begin,end,copy));
    }
    void Trace() {
        Helpers();
        Begin(Size(),Capacity());
        for (auto* p=begin;p!=end;++p) Value(*p);
    }
};
} // namespace unitids

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    for (auto f:{0x61e250,0x61e260,0x61e2e0,0x61e2f0}) Call(f);
    unitids::RunCase<unitids::List>(argc>1 ? std::atoi(argv[1]) : 512);
}
