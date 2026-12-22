#pragma once
#include "ai_brain_lua.h"
#include "platoonlua_fixture.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Platoon.h"
#include "../src/moho/Unit.h"

namespace platoonlua64 {
using namespace Moho;
using aibrain64::Check;
using aibrain64::Global;
template<class Bindings,unsigned N=8,unsigned M=3>
struct World : aibrain64::Host {
    EntityDB db;
    aibrain64::Vm game{*this};
    CScrLuaClassBinder cls{game.groups.sim,"moho.platoon_methods",PlatoonMethods(),"CPlatoon"};
    Bindings bindings{game.groups};
    Unit units[N];
    CPlatoon p[M];

    explicit World(const char* extraInit="") {
        sim.mEntities=&db;
        sim.mLua=game.L;
        sim.mArmies={&game.army};
        for (auto* f=game.groups.sim.First();f!=&cls;f=f->Next()) {
            Check(f!=nullptr);
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        }
        game.Initialize((platoonlua::Init(N,M)+extraInit).c_str());
        for (unsigned j=0;j<N;++j) {
            Check(units[j].CScriptObject::Attach(Global(game.L,platoonlua::UnitName(j).c_str())));
            units[j].mConstant.mEntity.value=0x400000+j;
        }
        for (unsigned j=0;j<M;++j) {
            auto& group=p[j];
            group.mSim=&sim;
            group.mArmy=&game.army;
            group.mUniqueName=j?platoonlua::GroupName(j):"ArmyPool";
            game.army.mPlatoons.push_back(&group);
            Check(group.Attach(Global(game.L,platoonlua::GroupName(j).c_str())));
        }
        CPlatoon expired;
        Check(expired.Attach(Global(game.L,"expired")));
    }
    void Run(const std::string& text) { aibrain64::Run(game.vm,text); }
    std::string Result() { return aibrain64::Result(game.vm); }
};
} // namespace platoonlua64
