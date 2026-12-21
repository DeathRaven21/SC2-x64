#include "unit_runtime.h"
#include "taskcounts.h"
#include "script_state.h"
#include "console.h"
#include "../entitymotor_fixture.h"

namespace motor {
using namespace bvser32;
struct Original {
    U sim[0xb20/4]{},bp[0x100/4]{};
    std::uint16_t samples[81]{};
    U heights[3]{P(samples),9,9},map=P(heights);
    U head=P(sim)+0xae8;
    float* vars[4]{};
    Original() {
        taskcounts32::Prepare(); Redirect();
        Word(P(sim)+0x8d0)=P(&map);
        Word(head)=Word(head+4)=head;
        Terrain(samples);
        for (U f:{0xb5e800,0x1078c50,0x1078cd0,0x1078d50,0x1078dd0}) Call(f);
        U index=0;
        for (U var:{0x18de2fc,0x18de338,0x18de374,0x18de3b0}) {
            U obj=Call(0x87a370,{0,0,0,0,0,P(sim)},{var});
            vars[index++]=reinterpret_cast<float*>(Call(Slot(obj,2),{0,obj}));
        }
        U base{};
        Call(0x7831c0,{0,P(&base)});
        Check(base==0x13740a4);
        Call(0x7831d0,{0,P(&base)},{0});
        Call(0x783410,{P(&base)});
    }
    ~Original() {
        for (U p=Word(P(sim)+0x9fc);p!=Word(P(sim)+0xa00);p+=4)
            if (U v=Word(p)) Call(Slot(v,0),{0,v},{1});
        if (U data=Word(P(sim)+0x9fc)) Call(0xbbc8a0,{},{data});
        for (U f:{0x10ad3c0,0x10ad350,0x10ad2e0,0x10ad270}) Call(f);
    }
    void Run(const Data& data,U i) {
        for (int j=0;j<4;++j) *vars[j]=data.vars[j];
        unit32::Entity actor;
        U e=actor.Obj(),fall[18]{},sink[15]{};
        Word(e+0x1a4)=P(sim);
        Word(e+0x194)=P(bp);
        Word(P(bp)+0xb0)=floats::Bits(data.size);
        std::memcpy(reinterpret_cast<void*>(e+0x98),&data.pose,28);
        std::memcpy(reinterpret_cast<void*>(e+0x1ac),&data.pose,28);
        Word(e+0x1cc)=floats::Bits(.25f);
        U f=P(fall),s=P(sink);
        Call(0x783370,{},{f});
        Call(0x784ba0,{},{s});
        Check(taskcounts32::Count(0x784190)==1 && taskcounts32::Count(0x7853b0)==1);
        Call(Slot(f,0),{0,f},{e});
        Call(Slot(s,0),{0,s},{e});
        auto push=[&](const Push& p) {
            Call(0x7837a0,{f,P(&p)},{floats::Bits(p.strength),p.uproot});
        };
        auto trace=[&]() {
            Pose p;
            std::memcpy(&p,reinterpret_cast<void*>(e+0x1ac),28);
            Print(floats::FromBits(fall[14]),floats::FromBits(fall[15]),floats::FromBits(fall[16]),
                  fall[17]!=0,p,floats::FromBits(Word(e+0x1cc)),Word(head)==e+0x60);
            std::memcpy(reinterpret_cast<void*>(e+0x98),&p,28);
        };
        push(data.a);
        if (data.two) push(data.b);
        for (U j=0;j<4;++j) {
            if (j==2 && !data.two) push(data.b);
            Call(Slot(f,1),{0,f},{e});
            trace();
        }
        sink[14]=floats::Bits(data.speed);
        Call(Slot(s,1),{0,s},{e});
        trace();
        Word(head)=Word(head+4)=head;
        for (U p:{s,f}) {
            if (i%3==0) Call(Slot(p,2),{0,p},{0});
            else if (i%3==1) Call(Slot(p+4,2),{0,p+4},{0});
            else Call(p==s?0x784c40:0x783420,{},{p});
        }
        Check(!taskcounts32::Count(0x784190) && !taskcounts32::Count(0x7853b0));
    }
};
} // namespace motor
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    console32::SetupCommands();
    int result=motor::Cases<motor::Original>(argc,argv);
    console32::FinishCommands();
    return result;
}
