#include "ai_brain_lua.h"
#include "attachlua_fixture.h"
#include "../src/moho/EntityAttachLua.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/UnitBlueprint.h"
#include <windows.h>

namespace attachlua {
using namespace aibrain64;

struct Native : Host {
    Vm game{*this};
    EntityLuaBindings entities{game.groups};
    EntityAttachLuaBindings bindings{game.groups};
    RUnitBlueprint bp{"actor",&rules};
    STIMap terrain{16,16};
    Unit actor;
    CUnitMotion motion{actor};
    Entity base,lamp;
    Entity* objects[3]{&base,&actor,&lamp};
    Native() {
        game.Describe("GetParent","moho.entity_methods",true);
        game.Initialize(init);
        sim.mMap=&terrain;
        sim.mLua=game.L;
        actor.mConstant.mBlueprint=&bp;
        actor.mSim=&sim;
        actor.mArmy=&game.army;
        actor.mVariable.mLayer=LAYER_Air;
        motion.mVertical=VerticalMotion::Bottom;
        Check(terrain.SetPlayableArea({0,0,16,16}));
        for (U i=0;i<3;++i) Check(objects[i]->CScriptObject::Attach(Global(game.L,names[i])));
    }
    ~Native() { actor.mUnitMotion=nullptr; }
    void Step(U i) {
        if (!(i%4)) {
            actor.mTransportLoad=3.5f;
            actor.mUnitMotion=(i/4)%5 ? &motion:nullptr;
            motion.mUnknown90=false;
        }
        aibrain64::Run(game.vm,"sample("+std::to_string(i)+")");
        std::printf("%s ",Result(game.vm).c_str());
        Emit(Bits(actor.mTransportLoad));
        Emit(U(motion.mState));Emit(motion.mUnknown90);
        for (auto* e:objects) {
            Emit(U(e->mAttachedEntities.size()));
            Emit(U(e->mParentBone));
            Emit(U(e->mBone));
            auto& r=e->mAttachOffset.rotation;
            auto& p=e->mAttachOffset.position;
            for (float f:{r.w,r.x,r.y,r.z,p.x,p.y,p.z}) Emit(Bits(f));
        }
    }
};
} // namespace attachlua

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return attachlua::Cases<attachlua::Native>(argc,argv);
}