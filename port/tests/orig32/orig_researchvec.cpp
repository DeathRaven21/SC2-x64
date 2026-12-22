#include "army_research.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../researchvec_fixture.h"

namespace researchvec {
using armyresearch32::InitMap;
using bvser32::Word;
struct Original {
    struct { U proxy=0,first=0,last=0,limit=0; } v;
    U source[3]{};
    U Size() const { return (v.last-v.first)/12; }
    U Capacity() const { return (v.limit-v.first)/12; }
    U At(U i) const { return v.first+12*i; }
    explicit Original(U seed) {
        InitMap(P(source),false);
        for (U i=0;i<seed%10;++i) {
            U item[]{seed*0xaba73u+((i*7)%11),seed^i,~i},result[2]{};
            Call(0x8115a0,{P(source)},{P(result),P(item)});
            Check(result[1]&255);
        }
        U copy[3]{};
        InitMap(P(copy),false);
        Check(Call(0x819260,{P(copy)},{P(source)})==P(copy));
        Check(copy[2]==source[2] && copy[1]!=source[1]);
        Check(Call(0x819260,{P(copy)},{P(copy)})==P(copy));
        if (seed%3==0) Call(0x871f70,{0,P(copy+3)},{P(copy)});
        else Call(seed%3==1?0x81d880:0x871ed0,{P(copy)});
        Check(!copy[1] && !copy[2]);
        U copies[2][3]{};
        Call(0x88aec0,{0,P(source)},{P(copies)});
        Call(0x88d400,{0,P(source)},{P(copies+1)});
        for (auto& map:copies) {
            Check(map[1]!=source[1] && map[2]==source[2]);
            if (map[2]) {
                U next=0;
                Call(0x81d3a0,{},{P(map),P(&next),Word(map[1])});
            }
        }
        Check(copies[0][1]!=copies[1][1]);
        Check(Call(0x886840,{},{P(source),P(source+3),P(copies+1)})==P(copies+2));
        for (auto& map:copies) {
            if (seed) {
                Show(map[2]);
                armyresearch32::Walk(P(map),[](U key,U p) {
                    Show(key);Show(Word(p));Show(Word(p+4));
                });
            }
            Call(0x81d8e0,{P(map)});
        }
    }
    ~Original() {
        Call(0x871fe0,{0,0,0,0,P(&v)});
        Check(!v.first && !v.last && !v.limit);
        Call(0x81d8e0,{P(source)});
        Check(!source[1] && !source[2]);
    }
    U First(U i) const {
        U h=Word(At(i)+4),p=0;
        Call(0x81d810,{P(&p),At(i)});
        Check(p==Word(h));
        return p==h?0:p;
    }
    void Resize(U n) {
        U arg[3]{};
        Check(Call(0x8191d0,{},{P(arg),P(source)})==P(arg));
        Call(0x881820,{0,n,P(&v)},{arg[0],arg[1],arg[2]});
        Check(Size()==n);
    }
    void Erase(U first,U last) {
        U next=0,old=Size();
        Check(Call(0x8833a0,{0,0,0,0,0,P(&v)},{P(&next),At(first),At(last)})==P(&next));
        Check(next==At(first) && Size()==old-(last-first));
    }
    void Insert(U index,U count,U src) {
        Call(0x883400,{},{P(&v),At(index),count,src==~0u?P(source):At(src)});
    }
    void Remove(U i,U seed) {
        U map=At(i),size=Word(map+8),h=Word(map+4);
        if (!size) return;
        Check(Call(0x81d2a0,{Word(h+4)})==Word(h+8));
        Check(Call(0x81d660,{Word(h+4)})==Word(h));
        U it=Word(h),next=0;
        for (U j=0;j<seed%size;++j) Call(0x81d690,{0,0,P(&it)});
        Show(Word(it+12));
        Check(Call(0x81d3a0,{},{map,P(&next),it})==P(&next));
        Show(next==h?~0u:Word(next+12));
    }
    void Dump(U i) const {
        Show(Word(At(i)+8));
        armyresearch32::Walk(At(i),[](U key,U p) { Show(key);Show(Word(p));Show(Word(p+4)); });
    }
};
} // namespace researchvec

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    vector32::Cleanup(0x8191d0,{0x81923f});
    vector32::Cleanup(0x8195a0,{0x81962f});
    vector32::Cleanup(0x883400,{0x8835cf,0x8836aa});
    vector32::Cleanup(0x88a440,{0x88a498});
    vector32::Cleanup(0x88cbd0,{0x88cc70});
    int result=researchvec::Run<researchvec::Original>(argc,argv);
    HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
    Call(0x891c60);
    researchvec::Check(vector32::captured);
    return result;
}
