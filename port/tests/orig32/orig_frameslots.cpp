#include "spatial_entities.h"
#include "bvser.h"
#include "../frameslots_fixture.h"

namespace frameslots {
using bvser32::Word;
struct Vector {
    U proxy=0,first=0,last=0,limit=0;
    void Allocate(U n,U cap) {
        if (cap) first=Call(0x886a70,{0,cap});
        last=first+4*n;limit=first+4*cap;
    }
    void Trace() const {
        U begin=0,end=0;
        Call(0x888b00,{P(&begin),P(this)});
        Call(0x888b10,{P(&end),P(this)});
        Check(begin==first && end==last);
        Show((end-begin)/4);Show((limit-begin)/4);
        for (U p=begin;p!=end;p+=4) Show(Word(p));
    }
    void Release() {
        Call(0x880290,{0,0,0,0,P(this)});
        Check(!first && !last && !limit);
    }
};

struct Original {
    Vector v;
    Original(U n,U cap) {
        v.Allocate(n,cap);
        for (U j=0;j<n;++j) Word(v.first+4*j)=j+1;
    }
    ~Original() { v.Release(); }
    void Insert(U index,U n,U value) {
        Call(0x883e50,{n},{P(&v),v.first+4*index,P(&value)});
    }
    void Assign(U n) {
        Vector other;
        other.Allocate(n,n);
        for (U p=other.first;p!=other.last;p+=4) Word(p)=n+17;
        Check(Call(0x888970,{},{P(&v),P(&other)})==P(&v));
        other.Release();
    }
    void Trace() const { v.Trace(); }
    void Swap(U i) {
        U a=i,b=~i;
        Call(0x881cc0,{P(&a),P(&b)});Show(a);Show(b);
        Call(0x881cc0,{P(&a),P(&a)});Show(a);
        Vector other;
        other.Allocate(i%5,i%5);
        for (U p=other.first;p!=other.last;p+=4) Word(p)=i+1;
        constexpr U swaps[]{0x885e60,0x885f20,0x885f70,0x886f00,0x887180,0x887240};
        for (U k=0;k<6;++k) {
            Call(swaps[k],{P(&v),0,(i+k)%3 ? P(&other):P(&v)});
            other.Trace();
        }
        other.Release();
    }
    void Ranges(U i) {
        U n=1+i%7,first=i%n,last=first+(i/7)%(n-first+1);
        Pair pairs[7]{};
        Triple triples[7]{},copy[7]{};
        for (U j=0;j<n;++j) {
            pairs[j]={i+j,~j};
            triples[j]={i+j,~j,j*3};
        }
        Vector p{0,P(pairs),P(pairs+n),P(pairs+7)};
        U pos=0;
        Check(Call(0x888de0,{P(&pos),0,0,0,0,P(&p)},{P(pairs+first),P(pairs+last)})==P(&pos));
        Show((pos-p.first)/8);
        Show(Call(0x889080,{P(&pos),0,P(&p.last)}));
        Show(Call(0x889010,{P(&pos),0,P(&p.last)}));
        for (U x=p.first;x!=p.last;x+=8) { Show(Word(x));Show(Word(x+4)); }
        Call(0x888b60,{0,0,0,0,P(&p)});Check(p.first==p.last);
        Vector t{0,P(triples),P(triples+n),P(triples+7)};
        Check(Call(0x88aa00,{0,t.first,t.last},{P(copy)})==P(copy+n));
        Call(0x888b20,{0,0,0,0,P(&t)});Check(t.first==t.last);
        for (U j=0;j<n;++j) { Show(copy[j].a);Show(copy[j].b);Show(copy[j].c); }
        Call(0x8802e0,{n,0,P(&v)});
        U end=0;
        Call(0x888bc0,{P(&end),P(&v)});Check(end==v.last);
        Call(0x888bd0,{0,0,0,0,P(&v)});Check(v.first==v.last);
    }
};
} // namespace frameslots

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    spatial32::Prepare();
    return frameslots::Run<frameslots::Original>(argc,argv);
}
