#include "aicondthreat_host.h"
#include "../aicondplan_fixture.h"

namespace aicondplan {
struct Original : aicondthreat::Original {
    U other[3][0xb8/4]{},deposits[5*4]{},point[7]{};
    U* entries[4]{other[0],base,other[1],other[2]};
    rulecatalog::Tree flags;
    Original() {
        strategy[0x4c/4]=P(&brain);
        for (U i:{0,2,3}) bases.Add(names[i],entries[i]);
        bases.Finish(P(strategy)+0x54);
        flags.Add("first",reinterpret_cast<void*>(1));
        flags.Add("second",nullptr);
        flags.Add("this-is-a-very-long-flag",reinterpret_cast<void*>(1));
        flags.Finish(P(strategy)+0x80);
    }
    void Configure(Plan p) {
        for (U i=0;i<4;++i) {
            auto* s=entries[i];
            s[0x68/4]=U(p.Active(i)) | (U(p.Naval(i))<<8);
            s[0xb0/4]=p.Engineer(i);
            s[0x84/4]=P(deposits);
            s[0x88/4]=P(deposits)+20*p.Deposits(i);
            s[0x8c/4]=P(deposits)+sizeof(deposits);
            s[0x90/4]=p.Built(i);
            s[0x94/4]=p.Allied(i);
            auto center=Center(p.Cell(i));
            std::memcpy(s+0xa0/4,&center,12);
        }
        sim[0x920/4]=p.Tick();
        point[1]=p.Radar();
        point[3]=p.LOS();
        strategy[0x94/4]=P(point);
        strategy[0x98/4]=P(point)+p.Bit(1)*28;
        strategy[0x9c/4]=P(point+7);
    }
    bool CheckRule(int kind,Plan p) {
        auto& spec=Spec();
        status[0xe8/4]=spec.kind=kind;
        stats32::Init(spec.one,p.Flag());
        spec.i=p.Age();
        spec.flag=p.Bit(2);
        auto result=Call(0x928c50,{},{P(status),P(&brain),0})&255;
        stats32::Take(spec.one);
        return result;
    }
    int Pick(bool defense) {
        U selected=defense ? Call(0x9634f0,{},{P(strategy)}):Call(0x9633c0,{P(strategy)});
        if (!selected) return -1;
        for (int i=0;i<4;++i) if (selected==P(entries[i])) return i;
        std::abort();
    }
};
} // namespace aicondplan

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 1;
    script32::Runtime runtime;
    aibrain32::Setup();
    for (auto f:{0x1067a50,0x1067c90,0xb661b0}) Call(f);
    return aicondplan::Cases<aicondplan::Original>(argc,argv);
}
