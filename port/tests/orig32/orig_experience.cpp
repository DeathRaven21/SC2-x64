#include "script_task.h"
#include "unit_runtime.h"
#include "../experience_fixture.h"

namespace experience {
using bvser32::Word;
static unsigned char& Byte(U p) { return *reinterpret_cast<unsigned char*>(p); }
static int __cdecl Move(void* to,U n,const void* src,U size) {
    Check(size<=n);std::memmove(to,src,size);return 0;
}
struct Army {
    U* vt;
    U methods[22]{},data[11]{};
    static U __thiscall GetStats(Army* a) { return P(a->data); }
    Army():vt(methods) {
        methods[21]=P(reinterpret_cast<void*>(GetStats));
        Check(Call(0x80ae40,{},{P(data),0})==P(data));
    }
    ~Army() {
        Call(0x8119a0,{0,0,0,0,P(data)+0x20});Call(0x80af00,{P(data)+0x14});Call(0x80aed0,{0,0,0,0,P(data)});
    }
};
struct Original {
    script32::State vm;
    Army army;
    unit32::Unit victim,sources[count];
    unit32::Entity other;
    U sim[0xb70/4]{},bp[count+1][0x900/4]{};
    U u=victim.Obj(),s=P(sim);
    explicit Original(const Sample& q) {
        Check(!vm.Run(script));
        U v=P(bp[count]);
        Word(u+0x1ac)=s;Word(u+0x19c)=v;Word(v)=0x135aef0;
        Word(u+0xb0)=Bits(100);Word(u+0xb4)=Bits(120);Word(u+0xb8)=Bits(134);
        Word(v+0x690)=q.mode;Word(v+0x67c)=q.value;Word(v+0x68c)=q.decay;Word(v+0x654)=Bits(q.radius);
        for (U i=0;i<count;++i) {
            auto& a=sources[i];
            const auto& p=q.source[i];
            U b=P(bp[i]),o=a.Obj();
            Call(0x4fb060,{},{a.Entity()});unit32::SetupEntity(a.Entity(),true);
            scripttask32::Attach(vm,a.Entity(),names[i]);
            Word(o+0x1ac)=s;Word(o+0x1b0)=P(&army);Word(o+0x19c)=b;Word(b)=0x135aef0;
            Byte(b+0x680)=p.enabled;Word(b+0x6ac)=p.table?5:0;
            Byte(o+0x366)=p.blocked;Word(o+0x310)=p.initial;Word(o+0x728)=Bits(p.factor);
            Word(o+0xb0)=Bits(p.x);Word(o+0xb4)=Bits(p.y);Word(o+0xb8)=Bits(p.z);
        }
    }
    ~Original() {
        for (U i=0;i<count;++i) {
            Invalidate(i);
            Call(0x4fb400,{},{sources[i].Entity()});
        }
        for (U p=Word(u+0x980);p!=Word(u+0x984);p+=4) Call(0xbbc8a0,{},{Word(p)});
        if (Word(u+0x980)) Call(0xbbc8a0,{},{Word(u+0x980)});
    }
    void Invalidate(U i) {
        auto& head=Word(sources[i].Obj()+4);
        while (head) {
            U p=head;head=Word(p+4);Word(p)=Word(p+4)=0;
        }
    }
    void Dead(U id,bool value) { Byte(sources[id].Obj()+0x18d)=value; }
    void Hit(U tick,U id,float amount) {
        Word(s+0x920)=tick;
        Call(0x79cb30,{},{u,id<count?sources[id].Obj():0,Bits(amount)});
    }
    void Award(U tick,U id) {
        Word(s+0x920)=tick;
        Call(0x79ccb0,{},{u,id<count?sources[id].Entity():id==count?other.Obj():0});
        for (auto& a:sources) Show(Word(a.Obj()+0x310));
    }
    void Trace() {
        Show((Word(u+0x984)-Word(u+0x980))/4);
        for (U p=Word(u+0x980);p!=Word(u+0x984);p+=4) {
            U r=Word(p),h=Word(r);
            Show(h?(h-sources[0].Obj()-4)/sizeof(sources[0]):count);
            Show(Word(r+8));Show(Word(r+12));
        }
        for (auto& a:sources) Show(Word(a.Obj()+4)!=0);
    }
    void Result() {
        U p=Call(0x64f9a0,{},{P(army.data),P("Experience_Earned"),0});
        Show(p?Word(p+0x24):0);
        Check(!vm.Top());
        Call(0x46f8c0,{},{vm.Get(),P("result")});
        std::puts(reinterpret_cast<const char*>(Call(0x41b060,{},{vm.Get(),U(-1)})));
        Call(0x426690,{},{vm.Get(),1});
    }
};
} // namespace experience
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    scripttask32::Setup();
    HookJump(0xefde0a,reinterpret_cast<void*>(experience::Move));
    int result=experience::Cases<experience::Original>(argc,argv);
    scripttask32::Finish();
    return result;
}
