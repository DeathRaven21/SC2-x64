#include "ai_brain_lua.h"
#include "animmap_native.h"
#include "animfsm_native.h"
#include "anim_native.h"
#include "unitanim_fixture.h"
#include "../src/moho/EntityClass.h"
#include "../src/moho/UnitAnimationLua.h"

namespace unitanim {
using namespace aibrain64;
struct Native : Host {
    Vm game{*this};
    UnitAnimationLuaBindings methods{game.groups,&sim};
    animmap::Native map;
    animfsm::Native fsm;
    Unit actor;
    explicit Native(U i) : map(i),fsm(i) {
        if (!i) {
            game.Describe("PopAnimSet","SendAnimEvent",true);
            animtest::Fixture::Enum<Moho::EAnimPackType>();
        }
        sim.mRules=&map.rules;
        game.groups.sim.Apply(game.L);
        lua_settop(game.L,0);
        Check(UnitMethods().Get(game.L).Push());
        lua_setglobal(game.L,"unit_methods");
        Run(game.vm,init);
        Check(actor.CScriptObject::Attach(Global(game.L,"actor")));
        actor.mUnitAnimation=i%9 ? &fsm.tree:nullptr;
        actor.mAnimationMap=i%11 ? &map.map:nullptr;
    }
    void Play(const std::string& text) { Run(game.vm,text); }
};
} // namespace unitanim

int main(int argc,char** argv) { return unitanim::Cases<unitanim::Native>(argc,argv); }
