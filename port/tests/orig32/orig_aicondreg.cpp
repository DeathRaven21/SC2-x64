#include "ai_brain_lua.h"
#include "skirmish_types.h"
#include "statvalues.h"
#include "unit_runtime.h"
#include "../aicondreg_fixture.h"

namespace aicondreg {
using namespace aibrain32;
struct Original {
    inline static Original* current;
    Case& t;
    Brain brain;
    Sim sim;
    unit32::Unit unit;
    U task[0x58/4]{},templates[0x34/4]{},a[0xe0/4]{},b[0xe0/4]{};
    U vt[6]{},first[0x158/4]{},second[0x158/4]{};
    stats32::Text lists[2][2]{};
    static U __thiscall AsEngineer(U* self) { return self[1] ? P(self):0; }
    static void __cdecl Log(const char* text,...) {
        Check(!std::strcmp(text,"Requesting Condition status for a non-existing condition through Id"));
    }
    static bool __stdcall Eval(U entry,U brain,U unit) {
        auto& d=*current;
        Check(brain==P(&d.brain) && (!unit || unit==d.unit.Obj()));
        auto result=d.t.Eval(unit!=0);
        Word(entry+0xec)=result;
        return result;
    }
    void Bind(const char* key,U* bp,U x,U z) {
        stats32::Text name{};
        stats32::Init(name,key);
        bp[0xdc/4]=x+256*z;
        Word(Call(0x90c770,{0,P(&name)},{P(templates)+0x24}))=P(bp);
        stats32::Take(name);
    }
    explicit Original(Case& c) : t(c) {
        current=this;
        brain.At(0xcc)=P(&sim);
        sim.data[0x8f0/4]=P(templates);
        Call(0x90b950,{},{P(templates),P(&sim)});
        Bind("original",a,2,2);
        Bind("second-unit-template",b,t.SizeX(),t.SizeZ());
        Call(0x9278e0,{},{P(task)});
        task[0x18/4]=P(&brain);
        vt[5]=P(reinterpret_cast<void*>(AsEngineer));
        for (auto* bp:{first,second}) {
            bool next=bp==second;
            bp[0]=P(vt);bp[1]=t.Engineer(next);
            auto I=[&](U id) { return t.I(id,next); };
            stats32::Init(*reinterpret_cast<stats32::Text*>(bp+0xc8/4),t.Template(next));
            stats32::Init(*reinterpret_cast<stats32::Text*>(bp+0x110/4),t.Text(21,next));
            bp[0x68/4]=I(9);bp[0xb4/4]=I(10);
            for (U i=11;i<=20;++i) bp[0xe8/4+i-11]=I(i);
            *reinterpret_cast<float*>(bp+0x12c/4)=float(I(22));
            for (U i=23;i<=25;++i) bp[0x130/4+i-23]=I(i);
            bp[0x14c/4]=I(26);bp[0x150/4]=I(27);
            auto* list=lists[next];
            stats32::Init(list[0],t.Text(28,next));
            stats32::Init(list[1],t.Text(29,next));
            bp[0x140/4]=P(list);bp[0x144/4]=P(list+2-I(30));bp[0x148/4]=P(list+2);
            *reinterpret_cast<float*>(bp+0x154/4)=float(I(31));
            bp[0xe4/4]=I(32);
        }
        U empty[0x118/4]{};
        Check(Call(0x928380,{0,0,0,0,P(empty)})==P(empty));
        Check(empty[4]==68 && !empty[0x104/4]);
        if (t.n%2) Call(0x927b40,{P(empty)});
        else Call(0x927af0,{0,0,0,0,0,P(empty)},{0});
    }
    ~Original() {
        Call(0x927960,{0,P(task)},{0});
        Call(0x90b9f0,{},{P(templates)});
        for (auto* bp:{first,second})
            for (U i:{0xc8,0x110}) Call(0x4034a0,{0,P(bp)+i});
        for (auto& list:lists) for (auto& text:list) stats32::Take(text);
        current=nullptr;
    }
    U Insert(bool next,bool direct) {
        skirmish32::Condition rule{};
        skirmish32::Init(0,P(&rule));
        rule.kind=t.Type(next);rule.flag=t.I(33,next);
        rule.number=float(t.I(34,next));
        rule.i=t.I(35,next);rule.j=t.I(36,next);
        stats32::Init(rule.category1,t.Text(37,next));
        stats32::Init(rule.category2,t.Text(38,next));
        stats32::Init(rule.one,t.Text(39,next));
        stats32::Init(rule.two,t.Text(40,next));
        rule.set1.Add(411+t.I(41,next));
        U bp=P(next ? second:first);
        U index=direct ? Call(0x927b90,{},{P(task),P(&rule),bp}):
                         Call(0x927cd0,{0,P(t.Base(next)),P(task)},{P(&rule),bp});
        Call(0x582720,{0,0,0,0,P(&rule)});
        return index;
    }
    U Count() const { return (task[9]-task[8])/4; }
    bool Status(U i,bool withUnit) { return Call(0x927f20,{P(task),0,i},{withUnit ? unit.Obj():0})&255; }
    void Indices() {
        for (U i=0;i<Count();++i) {
            U e=Word(task[8]+4*i);
            auto& c=*reinterpret_cast<skirmish32::Condition*>(e+8);
            auto& name=*reinterpret_cast<stats32::Text*>(e+0xf0);
            std::printf("[%d:%s:%s:%d]",int(Word(e+0xe8)),name.c_str(),c.two.c_str(),
                        int(Call(0x4045a0,{0,411,P(&c.set1.first)})&255));
        }
        std::printf(" c");
        for (U p=task[12];p!=task[13];p+=4) std::printf("%u",Word(p));
        std::printf(" q");
        for (U p=task[16];p!=task[17];p+=4) std::printf("%u",Word(p));
    }
};
} // namespace aicondreg
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 1;
    script32::Runtime runtime;
    aibrain32::Setup();
    HookJump(0xb7d2b0,reinterpret_cast<void*>(aicondreg::Original::Log));
    HookJump(0x928c50,reinterpret_cast<void*>(aicondreg::Original::Eval));
    return aicondreg::Cases<aicondreg::Original>(argc,argv);
}
