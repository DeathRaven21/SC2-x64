#include "ai_brain_lua.h"
#include "skirmish_types.h"
#include "statvalues.h"
#include "unit_runtime.h"
#include "../aicondrules_fixture.h"

namespace aicondrules {
using namespace aibrain32;
using Category=category32::Category;
struct Original {
    static inline Original* active=nullptr;
    Sim sim;
    Brain brain;
    Army army{brain,sim};
    unit32::Unit unit;
    U strategy[0xfc/4]{},global[0xb0/4]{},economy[0x84/4]{};
    U target[0x5a0/4]{},source[0x5a0/4]{};
    alignas(8) U status[0x118/4]{};
    Trial trial{};
    static float __thiscall Cap(void*) { return active->trial.Cap(); }
    static float __thiscall Used(void*) { return active->trial.Used(); }
    static bool __thiscall Research(void*,const stats32::Text* name) {
        Check(!std::strcmp(name->c_str(),"target"));
        return active->trial.Flag(2);
    }
    Category& Allowed() { return *reinterpret_cast<Category*>(P(&army)+0x1c0); }
    Category& Restricted() { return *reinterpret_cast<Category*>(unit.Obj()+0x698); }
    Category& Buildable() { return *reinterpret_cast<Category*>(P(source)+0x578); }
    skirmish32::Condition& Spec() { return *reinterpret_cast<skirmish32::Condition*>(status+2); }
    void Make(Category& set,U ordinal,bool include) {
        set.Reset();
        set.Init();
        set.helper=P(&sim.rules);
        if (include) set.Add(ordinal);
    }
    Original() {
        active=this;
        army.methods[0xa8/4]=P(reinterpret_cast<void*>(Cap));
        army.methods[0x58/4]=P(reinterpret_cast<void*>(Used));
        army.methods[0xec/4]=P(reinterpret_cast<void*>(Research));
        army.economy=P(economy);
        brain.At(0xd4)=P(strategy);
        strategy[0x4c/4]=P(&brain);
        sim.data[0x8f8/4]=P(global);
        Word(unit.Obj()+0x19c)=P(source);
        Word(unit.Obj()+0x1b0)=P(&army);
        target[0x5c/4]=45;source[0x5c/4]=34;
        *reinterpret_cast<float*>(target+0x520/4)=2.f;
        *reinterpret_cast<float*>(target+0x524/4)=3.f;
        Allowed().Init();Restricted().Init();Buildable().Init();
        Call(0x928380,{0,0,0,0,P(status)});
        stats32::Init(Spec().one,"target");
        army.stats.AddBlueprint("Units_Active",*reinterpret_cast<Blueprint*>(source),1.75f);
        army.stats.AddBlueprint("Units_BeingBuilt",*reinterpret_cast<Blueprint*>(source),.75f);
    }
    ~Original() {
        Call(0x927b40,{P(status)});
        Allowed().Reset();Restricted().Reset();Buildable().Reset();
        brain.At(0xd4)=0;
        active=nullptr;
    }
    void Prepare(Trial t) {
        trial=t;
        auto& rule=Spec();
        rule.i=t.Integer();rule.flag=t.Flag(0);rule.number=t.Threshold();
        stats32::Init(rule.category1,t.Category() ? "builder":"");
        Make(rule.set1,34,t.Flag(1));
        Make(Allowed(),45,!t.Flag(6));
        Make(Restricted(),45,t.Flag(5));
        Make(Buildable(),45,t.Flag(2));
        sim.rules.reply=t.Hit() ? P(target):0;
        strategy[0xac/4]=t.Difficulty();strategy[0xb4/4]=t.Flag(3);
        global[0xa8/4]=t.Flag(1)+256*t.Flag(2)+65536*t.Flag(3)+16777216*t.Flag(4);
        army.data[0x190/4]=t.Faction();army.data[0x1f4/4]=t.Ticks();
        *reinterpret_cast<float*>(economy+0x38/4)=t.Energy();
        *reinterpret_cast<float*>(economy+0x3c/4)=t.Mass();
        *reinterpret_cast<bool*>(unit.Obj()+0x18d)=!t.Alive();
        *reinterpret_cast<float*>(unit.Obj()+0x690+0x84)=t.EnergyFactor();
        *reinterpret_cast<float*>(unit.Obj()+0x690+0x88)=t.MassFactor();
    }
    bool Evaluate(int kind,Trial t) {
        status[0xe8/4]=Spec().kind=kind;
        status[0xec/4]=1;
        auto u=t.HasUnit() ? unit.Obj():0;
        if (kind==44 && !t.Hit()) u=0;
        auto value=Call(0x928c50,{},{P(status),P(&brain),u})&255;
        Check(value==status[0xec/4]);
        return value;
    }
};
} // namespace aicondrules
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 1;
    script32::Runtime runtime;
    aibrain32::Setup();
    return aicondrules::Cases<aicondrules::Original>(argc,argv);
}
