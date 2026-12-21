#include "ai_brain_lua.h"
#include "unitbuff_fixture.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/BuilderArm.h"
#include "../src/moho/CUnitCommand.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/WeaponBlueprint.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/EntityClass.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBuffLua.h"
#include <windows.h>

namespace unitbuff {
using namespace aibrain64;
struct Native : Host {
    Vm game{*this};
    EntityLuaBindings entities{game.groups};
    UnitBuffLuaBindings buffs{game.groups};
    struct Builder final : CAiBuilderImpl {
        void EnableRepairTasks(bool active) override { std::printf("repair%u ",U(active)); }
        void SetArmsEnabled(bool active) override { std::printf("arms%u ",U(active)); }
    } builder;
    struct Spec : ISpec {
        int next=1;
        int NextBlueprintOrdinal() override { return next++; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } catalog;
    RWeaponBlueprint turret{"turret",&catalog},numeric{"one",&catalog},dummy{"dummy",&catalog};
    RUnitBlueprint blueprint{"unit",&catalog};
    Unit actor,product;
    CBuilderArmManipulator arms[2];
    CAiAttackerImpl attacker;
    Entity plain;
    Native() {
        game.Describe("SetRegenRate","moho.entity_methods",true);
        game.Initialize(init);
        Check(UnitMethods().Get(game.L).Push());
        lua_setglobal(game.L,"unit_methods");
        Check(actor.CScriptObject::Attach(Global(game.L,"actor")));
        Check(product.CScriptObject::Attach(Global(game.L,"product")));
        Check(plain.CScriptObject::Attach(Global(game.L,"plain")));
        Check(attacker.Attach(Global(game.L,"attackManager")));
        actor.mConstant.mBlueprint=&blueprint;
        actor.GetAttributes().mBlueprint=&blueprint;
        PutCategory(game.L,rules,"catA",{1,77});
        PutCategory(game.L,rules,"catB",{139});
        turret.mLabel="Turret";
        numeric.mLabel="1";
        dummy.mLabel="Dummy";
        for (unsigned j=0;j<2;++j) {
            Check(arms[j].Attach(Global(game.L,j ? "arm1":"arm0")));
            builder.mArms.emplace_back().Set(&arms[j]);
            auto weapon=std::make_unique<UnitWeapon>();
            Check(weapon->Attach(Global(game.L,j ? "w1":"w0")));
            weapon->mAttributes.mBlueprint=j ? &numeric:&turret;
            weapon->mBlueprint=weapon->mAttributes.mBlueprint;
            attacker.mWeapons.push_back(std::move(weapon));
        }
    }
    void Run(U i,U dead,U gone,U lo,U hi) {
        Entity* targets[]{nullptr,&plain,&actor,&product};
        actor.mBuildTarget.Set(targets[(i/8)%4]);
        actor.mBuilder=i%5 ? &builder:nullptr;
        attacker.mDesired.mEntity.Set(targets[(i/3)%4]);
        attacker.SetAttackEnabled(i%2);
        actor.mAttacker=(i/4)%3 ? &attacker:nullptr;
        blueprint.mResolvedWeapons={&turret,&numeric,&dummy};
        blueprint.mResolvedWeapons.resize((i/39)%4);
        actor.mVariable.mUnknown115=dead;
        plain.mVariable.mUnknown115=gone;
        actor.mUnitVariable.mUnknown20=std::uint64_t(lo)|(std::uint64_t(hi)<<32);
        CUnitCommand command;
        command.mTarget.mType=(i%4)==3 ? STITARGET_Entity:STITARGET_Position;
        command.mTarget.mPosition={float(i)*.125f,3.25f,150.f-float(i)*.25f};
        plain.mPendingCoords.position=plain.mVariable.mTransform28.position={-1.25f,float(i)*.5f,3.5f};
        command.mTarget.mEntity.Set(&plain);
        auto& queue=builder.Commands();
        if (i%4) {
            queue.emplace_back().Set(i%4==1 ? nullptr:&command);
            queue.emplace_back().Set(&command);
        }
        actor.mVariable.mUnknown18=int(lo);
        blueprint.mDefense.mRegenRate=25.f-float(i)*0.125f;
        aibrain64::Run(game.vm,"sample("+std::to_string(i)+")");
        queue.clear();
        auto states=std::uint64_t(actor.mUnitVariable.mUnknown20);
        std::printf("%08x %08x %08x ",U(states),U(states>>32),U(actor.mVariable.mUnknown18));
        for (float f:{actor.mVariable.mUnknown1C[2],plain.mVariable.mUnknown1C[2],
                     actor.GetAttributes().mValues[24],actor.GetAttributes().mValues[26],
                     actor.mUnitVariable.mUnknown2C[1],actor.mUnitVariable.mUnknown2C[2]}) {
            U raw;
            std::memcpy(&raw,&f,sizeof(raw));
            std::printf("%08x ",raw);
        }
        std::printf("%x ",U(attacker.AttackEnabled()));
        for (auto& weapon:attacker.mWeapons) {
            std::printf("%x ",U(weapon->mTargetPriorities.size()));
            for (const auto& cat:weapon->mTargetPriorities) {
                std::printf("%x:",cat.mSet.mFirstWord);
                for (auto word:cat.mSet.mWords) std::printf("%x,",word);
            }
        }
        std::puts(Result(game.vm).c_str());
    }
};
} // namespace unitbuff

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return unitbuff::Cases<unitbuff::Native>(argc,argv);
}