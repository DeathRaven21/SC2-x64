#include "bvser.h"
#include "../ratingteams_fixture.h"

namespace ratingteams {
using bvser32::Word;
struct Original {
    U data[3]{};
    U self=P(data);
    bool alternate;
    explicit Original(bool alt):alternate(alt) {
        Call(0xb0dbf0,{0,0,0,0,self});
        Check(data[1] && !Size());
    }
    ~Original() {
        Call(alternate?0xb0cc80:0xb05600,{self});
        Check(!data[1] && !Size());
    }
    U Size() const { return data[2]; }
    U At(U index) const {
        U it=0;
        Check(Call(0xb0ccb0,{P(&it),self})==P(&it));
        while (index--) Call(0xb0de90,{0,0,P(&it)});
        return it;
    }
    bool Insert(int k,float v,int count) {
        U out[2]{},pair[]{U(k),Bits(v),U(count)};
        Check(Call(0xb0da70,{self},{P(out),P(pair)})==P(out));
        Check(Word(out[0]+12)==U(k));
        return out[1]&255;
    }
    void Add(int k,float v) {
        U p=Call(0xb0cc00,{self,P(&k)});
        Check(p && Word(p-4)==U(k));
        Call(0xb052a0,{p},{Bits(v)});
    }
    void Find(int k) const {
        U it=0;
        Check(Call(0xb0ccd0,{P(&it),self},{P(&k)})==P(&it));
        Print(it);
    }
    void Print(U it) const {
        if (it!=data[1]) Show(int(Word(it+12)),Word(it+16),int(Word(it+20)));
        else std::printf(" E");
    }
    void Erase(U first,U last) {
        U out=0;
        Check(Call(0xb0db30,{0,0,0,0,self,P(&out)},{At(first),At(last)})==P(&out));
        Print(out);
    }
    void Snapshot() const {
        std::printf(" M%u",Size());
        U it=At(0),end=0;
        Check(Call(0xb0ccc0,{P(&end),self})==P(&end) && end==data[1]);
        for (U i=0;i<Size();++i) {
            Check(it!=end);
            U copy=0;
            Check(Call(0xb0e770,{0,0,P(&it),0,P(&copy)})==P(&copy));
            Print(copy);
        }
        Check(it==end);
        for (U i=0;i<Size();++i) {
            Call(0xb0e780,{0,0,P(&it)});
            Check(it!=end);
            std::printf(" %d",int(Word(it+12)));
        }
        Check(it==At(0));
    }
};
} // namespace ratingteams
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return ratingteams::Run<ratingteams::Original>(argc,argv);
}
