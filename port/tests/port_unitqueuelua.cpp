#include "ai_brain_lua.h"
#include "unitqueuelua_fixture.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/EntityClass.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitQueueLua.h"
#include "gpg/Log.h"

namespace unitqueuelua {
using namespace aibrain64;
struct Debug : gpg::LogTarget {
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        if (category==1 && text.rfind("*AI DEBUG:",0)==0) std::fputs(text.c_str(),stdout);
    }
};
struct Native : Host {
    Vm game{*this};
    EntityLuaBindings entities{game.groups};
    UnitQueueBindings methods{game.groups};
    RUnitBlueprint actorBp{"unit",&rules},buildBp{"build",&rules};
    Unit actor;
    CUnitCommand commands[capacity];
    CUnitCommandQueue queue{&actor};
    Debug debug;
    CAiBuilderImpl builder;
    Native() {
        CUnitCommand::RegisterReflection();
        gpg::SER_RunHelpers();
        game.Describe("GetCurrentMoveLocation","moho.entity_methods",true);
        game.Initialize(init);
        Check(UnitMethods().Get(game.L).Push());
        lua_setglobal(game.L,"unit_methods");
        Check(actor.CScriptObject::Attach(Global(game.L,"actor")));
        actor.mConstant.mBlueprint=&actorBp;
        for (U i=0;i<capacity;++i) {
            auto name="cmd"+std::to_string(i+1);
            Check(commands[i].Attach(Global(game.L,name.c_str())));
        }
        PutCategory(game.L,rules,"allowed",{0,71});
        PutCategory(game.L,rules,"otherMask",{145});
        gpg::GetLogBuffer()->AddTarget(&debug);
    }
    ~Native() {
        gpg::GetLogBuffer()->RemoveTarget(&debug);
        actor.mBuilder=nullptr;
        actor.mCommandQueue=nullptr;
        queue.mCommands.clear();
    }
    void Play(const Trial& t) {
        actorBp.mBlueprintId=t.unitName;
        buildBp.mBlueprintId=t.buildName;
        actor.mBuilder=t.builder ? &builder:nullptr;
        buildBp.mBlueprintOrdinal=int(t.ordinal);
        actor.mCommandQueue=t.present ? &queue:nullptr;
        queue.mCommands.clear();
        for (U j=0;j<t.size;++j) {
            auto& c=commands[(j+t.offset)%capacity];
            queue.mCommands.emplace_back(&c);
            c.mVariable.mType=EUnitCommandType(t.types[j]);
            c.mConstant.mBlueprint=&buildBp;
            c.mVariable.mUnknown64=int(t.remaining[j]);
            auto* p=t.positions[j];
            c.mTarget=SCommandTarget(gpg::Vector3{p[0],p[1],p[2]});
            c.mVariable.mTarget.mPosition={p[3],p[4],p[5]};
        }
        aibrain64::Run(game.vm,"sample()");
        std::puts(Result(game.vm).c_str());
    }
};
} // namespace unitqueuelua
int main(int argc,char** argv) { return unitqueuelua::Run<unitqueuelua::Native>(argc,argv); }
