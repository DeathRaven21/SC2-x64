#include "ai_brain_lua.h"
#include "unitlinks_fixture.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/EntityClass.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitLinksLua.h"

namespace unitlinks {
using namespace aibrain64;
struct Native : Host {
    Vm game{*this};
    EntityLuaBindings entities{game.groups};
    UnitLinksBindings methods{game.groups};
    Unit actor,peer[count];
    CAiTransportImpl transport;
    CUnitCommand command;
    CUnitCommandQueue queue{&actor};
    Native() {
        game.Describe("GetTeleportBeacon","moho.entity_methods",true);
        game.Initialize(init);
        Check(UnitMethods().Get(game.L).Push());
        lua_setglobal(game.L,"unit_methods");
        Check(actor.CScriptObject::Attach(Global(game.L,"actor")));
        for (U i=0;i<count;++i) {
            auto name="peer"+std::to_string(i);
            Check(peer[i].CScriptObject::Attach(Global(game.L,name.c_str())));
        }
        transport.mUnit=&actor;
    }
    ~Native() {
        actor.mGuardTarget.Set(nullptr);
        actor.mEscortTarget.Set(nullptr);
        actor.mTransport=nullptr;
        actor.mCommandQueue=nullptr;
        transport.SetLinkedUnit(nullptr);
        queue.mCommands.clear();
    }
    Unit* Link(U index) { return index<count ? peer+index:nullptr; }
    void Play(const Trial& t) {
        Entity* members[count]{};
        for (U i=0;i<t.size;++i) members[i]=&peer[(i+t.first)%count];
        auto& list=actor.mEscorts.mMembers;
        list.ResetStorage();
        list.InsertRange(list.end(),members,members+t.size);
        auto& guards=actor.mGuards.mMembers;
        guards.ResetStorage();
        for (U i=0;i<count-t.size;++i) members[i]=&peer[(i+t.first+t.size)%count];
        guards.InsertRange(guards.end(),members,members+count-t.size);
        actor.mGuardTarget.Set(Link(t.ferry));
        actor.mEscortTarget.Set(Link(t.escort));
        actor.mCommandQueue=t.mode ? &queue:nullptr;
        queue.mCommands.clear();
        if (t.mode>=2) {
            queue.mCommands.emplace_back(t.mode==2 ? nullptr:&command);
            queue.mCommands.emplace_back(&command);
        }
        command.mUnit.Set(t.mode<4 ? nullptr:Link(t.ferry));
        actor.mVariable.mUnknown18=int(t.flags);
        actor.mTransport=t.transport ? &transport:nullptr;
        transport.SetLinkedUnit(Link(t.linked));
        if (auto* target=Link(t.linked)) {
            target->mVariable.mUnknown115=t.dead;
            target->mUnknown1A1=t.destroyed;
            target->mVariable.mTransform28.position={t.point[0],t.point[1],t.point[2]};
        }
        aibrain64::Run(game.vm,"sample()");
        std::printf("%08x %s\n",U(actor.mVariable.mUnknown18),Result(game.vm).c_str());
    }
};
} // namespace unitlinks
int main(int argc,char** argv) { return unitlinks::Run<unitlinks::Native>(argc,argv); }
