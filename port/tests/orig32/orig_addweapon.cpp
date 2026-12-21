#include "addweapon_bp.h"
#include "unit_runtime.h"
#include "spatial_entities.h"
#include "../addweapon_fixture.h"

namespace addweapon {
using bvser32::Word;
using floats::Bits;
struct Army {
    U methods[8]{},vt=P(methods),brain[0xf4/4]{};
    scripttask32::Stage stage;
    static U __thiscall GetBrain(U* self) { return P(self+1); }
    Army() { methods[7]=P(reinterpret_cast<void*>(GetBrain));Word(P(brain)+0xe4)=P(stage.data); }
};
struct Original {
    script32::State vm;
    unit32::Unit unit;
    unit32::Entity victim;
    Army army;
    Blueprint data[10];
    U sim[0xb70/4]{},body[0x900/4]{},queue[11]{},a=0,u=unit.Obj(),v=victim.Obj();
    Original() {
        Word(0x18cebbc)=0x7fc00000;Word(0x18f9ab8)=0;
        Check(!vm.Run(setup));
        U original=Word(u+8);
        Call(0x4fb060,{},{u+8});Word(u+8)=original;
        scripttask32::Attach(vm,u+8,"unit");
        Word(u+0x19c)=P(body);Word(u+0x1ac)=P(sim);Word(u+0x1b0)=P(&army.vt);
        Word(u+0x198)=3;Word(u+0x154)=1;Word(u+0x75c)=P(queue);
        Word(v+0x190)=9;Word(v+0x194)=P(body);Word(v+0x1a4)=P(sim);
        Word(v+0x14c)=1;Word(v+0xa8)=Bits(2);
    }
    void Vectors() {
        for (U k=0;k<2;++k) {
            U raw[4]{},vec=P(raw),value=4,out=0,fn=k?0x69b930:0x69b550;
            Check(Call(k?0x69ac00:0x69aa00,{0,0,0,0,2,vec})&255);
            Call(fn,{2},{vec,raw[2],P(&value)});
            Call(k?0x69b800:0x69b430,{0,vec},{12});
            value=7;Call(fn,{1},{vec,raw[1],P(&value)});
            value=9;Call(fn,{4},{vec,raw[2]-4,P(&value)});
            Call(k?0x69abb0:0x69a9b0,{},{vec,P(&out),raw[1]+4,raw[1]+12});
            Check(out==raw[1]+4 && raw[2]==raw[1]+20);
            for (U p=raw[1];p<raw[2];p+=4) Print(Word(p));
            Call(k?0x69ac40:0x69aa40,{0,0,0,0,vec});
            Check(!raw[1] && !raw[2] && !raw[3]);
        }
    }
    U Slot(U i) const { return Word(Word(a+0x90)+4*i); }
    void Trace(U i) {
        U w=Slot(i),task=Word(Word(a+0xa0)+4*i);
        Check(Word(task+0x28)==w && Word(task+0x2c)==a && Word(task+0x30)==u);
        U fire=Word(w+0x58),ft=Word(fire+12),at=Word(task+12);
        Check(Word(at+12)==a+0x54 && Word(ft+12)==a+0x54);
        Print(U(Byte(ft+24))+2*U(Byte(at+24))+4*U(Byte(w+0x10c))+8*U(Word(w+0x5c)));
        Print(Word(ft+20));Print(Word(at+20));Print(Word(fire+36));Print(Word(w+0xa0));
    }
    void Add(U i,const Sample& s) {
        auto& bp=data[i];bp.Prepare(i,s);Byte(u+0x9b2)=0;
        U w=Call(0x6948b0,{0,a},{bp.b});
        Check(Word(w+0x94)==i && w==Slot(i) && Word(w+0x48)==bp.b);
        Check(Byte(u+0x9b2) && taskcounts32::Count(0x69adc0)==int(i+1));
        Check((Word(a+0x94)-Word(a+0x90))==4*(i+1));
        Check((Word(a+0xa4)-Word(a+0xa0))==4*(i+1));
        Trace(i);Print(U(Byte(a+0xad)));
    }
    void Run(const Sample& s) {
        Call(0xb7f3f0,{P(sim)+0x58});
        a=Call(0x6934c0,{},{u});Word(u+0x848)=a;
        for (U i=0;i<s.count;++i) Add(i,s);
        U target[8]{1,0,0,Bits(2),0,0,~0u,0};
        Call(0x664000,{P(target+1),v});
        Call(0x6946b0,{0,a},{P(target)});
        for (U k=0;k<7;++k) {
            Word(u+0x740)=s.hold && k==3;
            if (k==2 || k==4) Call(0x7de660,{0,0,0,0,Slot(s.toggle)},{k==4?1u:0u});
            army.stage.Tick();Print(Word(a+0x88));Trace(0);
            if (s.toggle) Trace(s.toggle);
        }
        target[0]=0;Call(0x664000,{P(target+1),0});
        Call(0x6946b0,{0,a},{P(target)});
        army.stage.Tick();
        Add(s.count,s);
        Call(0x693b30,{0,a});Word(u+0x848)=0;
        Call(0x6937a0,{0,a},{1});army.stage.Tick();
        Check(!taskcounts32::Count(0x69adc0) && !taskcounts32::Count(0x7e71b0));
        Check(!taskcounts32::Count(0x409980) && !taskcounts32::Count(0x409ab0));
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,P(sim)+0x58,P(digest)});
        for (auto word:digest) Print(word);
        Check(!Word(v+4) && !vm.Top());
        U L=vm.Get();Call(0x46f8c0,{},{L,P("result")});
        std::printf("[%s]",reinterpret_cast<char*>(Call(0x41b060,{},{L,U(-1)})));
        Call(0x426690,{},{L,1});Check(!vm.Run("result=''"));
    }
    ~Original() { Call(0x4fb400,{},{u+8}); }
};
} // namespace addweapon
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    weaponvm::Prepare();spatial32::Prepare();
    int rc=addweapon::Cases<addweapon::Original>(argc,argv);
    weaponvm::Finish();
    return rc;
}
