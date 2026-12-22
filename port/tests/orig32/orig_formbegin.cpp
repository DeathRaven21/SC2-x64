#include "bvser.h"
#include "../formbegin_fixture.h"

namespace formbegin {
using bvser32::Word;
struct Original {
    U users[4][0x300/4]{},data[0x60/4]{},form=P(data),selected[3]{};
    Original() {
        Check(Call(0xa367c0,{},{form})==form);
        Check(Call(0x9ca190,{0,P(selected)})==P(selected));
    }
    ~Original() {
        Call(0x9ca220,{P(selected)});
        Call(0x9ca220,{form});
        for (auto& u:users) Check(!u[2]);
    }
    void Append(U target,U actor) {
        U out[3]{};
        Call(0x9c5d70,{0,0,0,0,P(out)},{target,actor});
    }
    void Load(const Plan& p) {
        for (U j=0;j<4;++j) {
            auto* u=users[j];
            u[0x288/4]=p.Movement(j);
            if (p.Has(j)) Append(P(selected),P(u));
            Append(form,P(u));
            if (p.Expire(j)) while (U link=u[2]) {
                u[2]=Word(link+4);
                Word(link)=Word(link+4)=0;
            }
        }
        data[4]=1;
        for (U j=0;j<9;++j) data[5+j]=Bits(float(1+j));
        data[0x38/4]=p.Index();
        data[0x3c/4]=24;
        data[0x40/4]=p.Count();
        for (U j=0;j<7;++j) data[0x44/4+j]=Bits(float(10+j));
    }
    void Trace() {
        std::printf(" %u/%u/%d/%d",selected[2],data[2],int(data[3]&255),int(data[4]));
        for (U i=5;i<24;++i) std::printf(" %x",data[i]);
    }
    void Start(bool value) { Call(0xa369d0,{P(selected)},{form,U(value)}); }
    void Classify() { std::printf(" C%u",Call(0xa36910,{},{P(selected)})); }
    void Cycle() { Call(0xa36a30,{0,form}); }
    void Clear() { Call(0xa36a50,{form}); }
};
} // namespace formbegin
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return formbegin::Run<formbegin::Original>(argc>1?std::atoi(argv[1]):512);
}
