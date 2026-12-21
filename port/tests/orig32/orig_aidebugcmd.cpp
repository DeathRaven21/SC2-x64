#include "console.h"
#include "platoon.h"
#include "skirm_setup.h"
#include "../aidebugcmd_fixture.h"

namespace aidebugcmd {
using namespace platoon32;
struct Original : bases32::World {
    Sample sample;
    unitmap32::Node sentinel{};
    U tasks[5]{},list[12]{},bp[3][0x94/4]{},res[0x78/4]{},members[3]{};
    U queue[0xb70/4]{},selection[4]{0,0,P(members),P(members)};
    unit32::Unit units[3];
    static U __thiscall Parse(void*,category32::Category* out,const char* key) {
        Check(!std::strcmp(key,"STRUCTURE -FACTORY"));
        out->Init();
        out->helper=P(&current->sim.rules);
        return P(out);
    }
    explicit Original(Sample s) : sample(s) {
        Apply(vm);
        blueprint32::Run(vm,init);
        brain.Attach(vm,"brain");
        Call(0xb7f3f0,{P(queue)+0x58});
        queue[0x954/4]=0xff;queue[0x8dc/4]=P(vm.wrapper);
        reinterpret_cast<unsigned char*>(queue)[0x906]=s.i%6!=0;
        sentinel.nil=1;sentinel.left=sentinel.right=sentinel.parent=&sentinel;
        db[1]=P(&sentinel);
        sim.rules.vt[51]=P(reinterpret_cast<void*>(Parse));
        Call(0x408d00,{P(tasks)});
        brain.At(0xf0)=P(tasks);
        army[0x26c/4]=P(&brain);
        army[0x2c0/4]=army[0x2c4/4]=P(list);
        army[0x2c8/4]=P(list+12);
        Check(Call(0x953500,{},{P(res),P(&sim)})==P(res));
        strategy[0x7c/4]=P(res);
        for (U j=0;j<3;++j) {
            U u=units[j].Obj(),e=u+8;
            Call(0x4fb060,{},{e});unit32::SetupEntity(e,true);
            scripttask32::Attach(vm,e,("u"+std::to_string(j)).c_str());
            auto* b=bp[j];b[1]=P(&sim.rules);b[8]=15;b[0x5c/4]=j+1;
            Assign(P(b)+8,j==1?"ucl0002":"test");
            Word(u+0x198)=10+j;Word(u+0x19c)=P(b);
            Word(u+0x1ac)=P(&sim);Word(u+0x1b0)=P(army);
            Word(u+0x18c)=U(j==2 && s.i%3==0)<<8;
            members[j]=units[(j+s.i)%3].Entity();
        }
        selection[3]+=4*(s.i%4);
    }
    ~Original() {
        for (auto& u:units) Call(0x80f1d0,{0,P(army)},{u.Obj()});
        while (army[0x2c4/4]>P(list)) Call(0x80efd0,{0,P(army)},{list[0]});
        Call(0x408d40,{},{P(tasks)});brain.At(0xf0)=0;
        for (U j=0;j<3;++j) {
            Call(0x4fb400,{},{units[j].Entity()});
            Call(0x4034a0,{0,P(bp[j])+8});
        }
        strategy[0x7c/4]=0;
        Call(0x953670,{},{P(res)});
        if (queue[0xaac/4]) Call(0xbbc8a0,{},{queue[0xaac/4]});
    }
    void Command(U id,Args args) {
        console32::TempArgs values;
        for (auto* s:args) values.Push(s);
        static constexpr U callbacks[]={0x72b0b0,0x72b1f0,0x72b2d0,0x72b380,0x72b3e0};
        Call(callbacks[id],{},{P(queue),P(&values),0,P(army),P(selection)});
        for (U p=queue[0xaac/4];p!=queue[0xab0/4];p+=sizeof(console32::Text)) {
            std::printf("[%s]",reinterpret_cast<console32::Text*>(p)->c_str());
            Call(0x4034a0,{0,p});
        }
        queue[0xab0/4]=queue[0xaac/4];
    }
    void Trace() {
        U b=Base(sample.BaseName());
        Check(b);
        for (U k:{0x7c,0x98,0xa0,0xa4,0xa8,0xac}) Emit(Word(b+k));
        for (auto& u:units) Emit(Word(u.Obj()+0x880)==b);
        auto n=(army[0x2c4/4]-P(list))/4;
        Emit(n);
        for (U j=0;j<n;++j) {
            auto p=list[j];Emit(Word(Word(p+0x100)+0x40));
            for (U q=Word(p+0x38);q<Word(p+0x3c);q+=4) {
                U squad=Word(q);
                Emit(Word(squad+0x28));
                for (U k=Word(squad+8);k<Word(squad+12);k+=4) Emit(Word(Word(k)+0x190));
            }
        }
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,P(queue)+0x58,P(digest)});
        floats::Print(digest);
        std::printf("[%s]\n",Result(vm).c_str());
        Check(!vm.Top());
    }
};
} // namespace aidebugcmd

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    console32::PrepareOutput();
    bases32::Register();
    platoon32::Register();
    for (std::uint32_t f:{0x107eb90,0x107ed30,0x1084420,0x1084440,0xb661b0}) Call(f);
    return aidebugcmd::Cases<aidebugcmd::Original>(argc,argv);
}
