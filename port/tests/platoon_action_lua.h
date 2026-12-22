#pragma once
#include "platoon_order_host.h"
#include "platoon_action_script.h"

namespace platoonactions64 {
using namespace aibrain64;
template<class Bindings>
struct Script {
    porder::Native& d;
    struct Registry {
        LuaInitGroups groups;
        CScrLuaClassBinder cls{groups.sim,"moho.platoon_methods",PlatoonMethods(),"CPlatoon"};
        Bindings bindings{groups};
    };
    static Registry& Methods() {
        static Registry r;
        return r;
    }
    static void Describe() {
        auto& r=Methods();
        for (auto* f=r.groups.sim.First();f!=&r.cls;f=f->Next()) {
            Check(f!=nullptr);
            std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
        }
    }
    explicit Script(porder::Native& owner) : d(owner) {
        Methods().groups.sim.Apply(d.game.L);
        aibrain64::Run(d.game.vm,platoonactions::Init());
        Check(d.platoon.Attach(Global(d.game.L,"p0")));
        for (unsigned j=0;j<porder::N;++j)
            Check(d.units[j].CScriptObject::Attach(Global(d.game.L,platoonlua::UnitName(j).c_str())));
    }
    void Run(const std::string& call) {
        aibrain64::Run(d.game.vm,"trace("+call+")");
        std::printf("%s ",aibrain64::Result(d.game.vm).c_str());
    }
};
} // namespace platoonactions64
