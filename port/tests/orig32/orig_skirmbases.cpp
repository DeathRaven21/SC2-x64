#include "skirm_setup.h"
#include "../skirmbases_fixture.h"

namespace skirmbases {
using namespace aibrain32;
struct Original : bases32::World {
    Trial t;
    U vt[6]{},bp[0x90/4]{},methods[6]{},items[limit][0x68/4]{},list[limit]{};
    static U __thiscall Engineer(void*) { return 0; }
    static void __thiscall Form(U* self,U owner) {
        Check(owner==P(&current->brain));
        Value(self[0x38/4]+0x400);
    }
    explicit Original(Trial trial) : t(trial) {
        Apply(vm);
        blueprint32::Run(vm,init);
        brain.Attach(vm,"brain");
        if (t.i%3) markers.Put(4,16,7,38,"bay");
        if (t.i%4) markers.Put(4,35,-4,65,"coast");
        blueprint32::Run(vm,"setup("+std::to_string(t.i)+")");
        std::printf("%s ",Result(vm).c_str());
        Value(strategy[0x5c/4]);
    }
    ~Original() {
        if (t.i%2) Call(0x408db0,{0,0,0,0,P(stage)});
    }
    void Describe(const char* name) {
        U b=Base(name);
        Check(b && Word(b+0x34)==P(&brain) && !std::strcmp(Text(b+0x4c),name));
        Value(Word(b+0x68)&255); Value((Word(b+0x68)>>8)&255); Value(Word(b+0x6c)); Value(Word(b+0x70));
        Value(Word(b+0x7c)); Value((Word(b+0x88)-Word(b+0x84))/20); Value(Word(b+0x90)); Value(Word(b+0x94));
        Value(Word(b+0x98)); Value(Word(b+0x9c));
        Value(Word(b+0xa0)); Value(Word(b+0xa4)); Value(Word(b+0xa8));
        Value(Word(b+0xac)); Value(Word(b+0xb0)&255); Value(Word(b+0xbc)-Word(b+0xb8));
        for (U offset:{0x38,0x3c,0x40}) {
            U job=Word(b+offset);
            Check(Word(job+0x18)==P(&brain) && Word(job+12) && !(Word(job+20)&255) && !std::strcmp(Text(job+0x38),name));
            for (U j=0;j<3;++j) Value((Word(job+0x2c)>>(j*8))&255);
            Value(Word(job+0x30)); Value(Word(job+0x34)); Value(Call(0x94d560,{0,job}));
        }
        Value(Word(Word(b+0x40)+0x54)); Value(Word(Word(b+0x44)+16));
    }
    void Work() {
        U job=Word(Base("INITIAL")+0x40);
        methods[3]=P(reinterpret_cast<void*>(Form));
        vt[5]=P(reinterpret_cast<void*>(Engineer));
        bp[0]=P(vt);
        bp[0x6c/4]=1;
        for (U j=0;j<t.Count();++j) {
            auto* item=items[j];
            list[j]=P(item);
            item[0]=P(methods); item[1]=P(&brain);
            item[0x38/4]=j;
            item[0x40/4]=t.Priority(j);
            item[0x48/4]=P(bp);
            item[0x5c/4]=t.Blocked(j);
        }
        Word(job+0x20)=P(list); Word(job+0x24)=P(list+t.Count()); Word(job+0x28)=P(list+limit);
        U forced[limit]{};
        std::memcpy(forced,list,sizeof(list));
        Call(0x9517d0,{},{P(forced),P(forced+t.Count()),0,0x94d400});
        for (U j=0;j<t.Count();++j) Value(Word(forced[j]+0x38));
        Call(0x94d550,{job,t.i%2});
        Call(0x94d640,{job,t.Period()});
        Value(Word(job+0x2c)&255);
        for (U j=0;j<18;++j) {
            Value(Call(0x94d560,{0,job}));
            Value(Word(job+0x34)); Value((Word(job+0x2c)>>8)&255);
        }
        for (U j=0;j<t.Count();++j) Value(Word(list[j]+0x38));
        Call(0x408ec0,{0,P(stage)});
        Word(job+0x20)=Word(job+0x24)=Word(job+0x28)=0;
    }
};
} // namespace skirmbases

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 1;
    script32::Runtime runtime;
    bases32::Register();
    std::uint32_t counts[3]{0,Call(0x924000),0};
    bvser32::Word(counts[1])=bvser32::Word(counts[1]+4)=bvser32::Word(counts[1]+8)=counts[1];
    reinterpret_cast<unsigned char*>(counts[1])[0x2d]=1;
    Call(0x91d550,{P(counts)});
    blueprint32::Check(!counts[1] && !counts[2]);
    std::uint32_t empty[0x54/4]{};
    blueprint32::Check(Call(0x94d4c0,{},{P(empty)})==P(empty));
    blueprint32::Check(!empty[3] && !empty[6] && empty[12]==50 && Call(0x94d560,{0,P(empty)})==50);
    Call(0x94d2c0,{0,P(empty)},{0});
    Call(0x106d330); Call(0x106d340);
    aibrain32::Describe();
    return skirmbases::Cases<skirmbases::Original>(argc,argv);
}
