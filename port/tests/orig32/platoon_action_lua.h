#pragma once
#include "platoon_lua.h"
#include "platoon_order_host.h"
#include "../platoon_action_script.h"

namespace platoonactions32 {
using namespace platoon32;
inline void Prepare(std::initializer_list<U> forms) {
    platoonlua32::Prepare(forms);
    buildcheck::Prepare();
    for (unsigned f:{0x107cb20,0x107cb40,0x107cb80,0x107cc50,0x10709f0,
                     0x107cc70,0x107cc90,0x107ccb0,0x107d410,0xb661b0}) Call(f);
}
struct Script {
    porder::Original& d;
    explicit Script(porder::Original& owner) : d(owner) {
        Word(Word(d.vm.Get())+0x22c)=d.sim;
        blueprint32::Run(d.vm,platoonactions::Init());
        d.platoon.Attach(d.vm,"p0");
        for (U j=0;j<porder::N;++j) {
            auto e=d.units[j].Entity();
            Call(0x4fb060,{},{e});
            unit32::SetupEntity(e,true);
            scripttask32::Attach(d.vm,e,platoonlua::UnitName(j).c_str());
        }
    }
    ~Script() {
        for (auto& unit:d.units) {
            Call(0x4fb400,{},{unit.Entity()});
            unit32::SetupEntity(unit.Entity(),true);
        }
        Word(Word(d.vm.Get())+0x22c)=0;
    }
    void Run(const std::string& call) {
        blueprint32::Run(d.vm,"trace("+call+")");
        std::printf("%s ",aibrain32::Result(d.vm).c_str());
    }
};
} // namespace platoonactions32
