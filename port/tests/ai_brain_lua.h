#pragma once
#include "../src/moho/AiBrainLua.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/CategoryLua.h"
#include "../src/moho/CommandLine.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/ScriptState.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
extern "C" {
#include <lua.h>
}

namespace aibrain64 {
using namespace Moho;
inline void Check(bool ok) { if (!ok) std::abort(); }

inline LuaObject Global(lua_State* L,const char* name) {
    lua_getglobal(L,name);
    LuaObject value(L,-1);
    lua_pop(L,1);
    return value;
}
inline void Run(ScriptState& vm,const std::string& source) {
    if (!vm.Run(source,"@fixture") && !lua_gettop(vm.Get())) return;
    auto* error=lua_tostring(vm.Get(),-1);
    std::fprintf(stderr,"brain: %s\n",error ? error : "stack mismatch");
    std::abort();
}
inline std::string Result(ScriptState& vm) {
    auto* L=vm.Get();
    lua_getglobal(L,"result");
    std::string s=lua_tostring(L,-1);
    lua_pop(L,1);
    return s;
}
inline void PutCategory(lua_State* L,RRuleGameRules& rules,const char* name,
                        std::initializer_list<unsigned> ordinals) {
    EntityCategory c;
    c.mHelper.mRules=&rules;
    for (auto i:ordinals) c.mSet.Add(i);
    auto value=MakeLuaCategory(L,c);
    Check(value.Push());
    lua_setglobal(L,name);
}
struct Catalog : RRuleGameRules {
    int calls=0,finds=0;
    std::string lookup;
    RUnitBlueprint* reply=nullptr;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State* L,int) override {
        ++calls;
        return Global(L,"generated");
    }
    RUnitBlueprint* FindUnit(const RResId& name) override {
        ++finds;
        lookup=name.mName;
        return reply;
    }
};
struct Army : SimArmy {
    CAiBrain* brain=nullptr;
    Sim* sim=nullptr;
    CArmyStats stats;
    CEconomy* economy=nullptr;
    CEconomy* GetEconomy() override { return economy; }
    Sim* GetSim() const override { return sim; }
    CAiBrain* GetBrain() const override { return brain; }
    CArmyStats* GetStats() override { return &stats; }
    Army(CAiBrain& owner,Sim* token) : brain(&owner),sim(token),stats(&owner) {
        owner.mArmy=this;
        owner.mSim=sim;
    }
};

struct Host : AiBrainLuaHost {
    CommandLine args{0,nullptr};
    Catalog rules;
    Sim sim;
    const CommandLine& Arguments() const override { return args; }
};
struct Vm {
    LuaInitGroups groups;
    AiBrainLuaBindings bindings;
    ScriptState vm;
    lua_State* L=vm.Get();
    CAiBrain self,other;
    Army army,enemy;
    explicit Vm(Host& host) : bindings(groups,host),army(self,&host.sim),enemy(other,&host.sim) {
        host.sim.mRules=&host.rules;
        host.sim.mArmies={nullptr,&army};
        gpg::SER_RunHelpers();
    }
    void Describe(const char* first,const char* last,bool cls=false) {
        auto* f=groups.sim.First();
        while (f && std::strcmp(first,f->Name())) f=f->Next();
        for (;;f=f->Next()) {
            Check(f!=nullptr);
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
            if (!std::strcmp(last,f->Name())) break;
        }
        if (cls) {
            while (f->Next()) f=f->Next();
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        }
    }
    void Initialize(const char* init) {
        groups.sim.Apply(L);
        Check(lua_gettop(L)<=1);
        lua_settop(L,0);
        Run(vm,init);
        Check(self.Attach(Global(L,"brain")) && other.Attach(Global(L,"other")));
        Check(!lua_gettop(L));
    }
};
} // namespace aibrain64
