#include "cmdr_native.h"
#include "platoon_power_fixture.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/PlatoonUnitAbility.h"
#include "../src/moho/ReconBlip.h"

namespace power {
using namespace aibrain64;
struct Driver : cmdr::Native,IAiCommandILDispatch {
    struct PowerRules : porder::Rules {
        EntityCategory ParseCategory(const char* name) override {
            std::printf("(%s) ",name);
            EntityCategory out;
            out.mSet.Add(33);
            return out;
        }
    } rules;
    STIMap map{256,256};
    SpatialDB spatial{256,256};
    gpg::BitArray2D mask{256,256};
    BuildOccupancy space{map,mask,mask,&spatial};
    CAiReconDBImpl recon;
    ReconBlip blip;
    Unit enemies[Slots];
    std::unique_ptr<SpatialEntry> entries[Slots];
    AiSkirmishResourceManager local{sim};
    std::unique_ptr<RAbilityBlueprint> abilities[4];
    CUnitCommandIL urgent;
    void Wake() override { ++wakes; }
    void DetachAll() override { std::abort(); }
    explicit Driver(Case s) : cmdr::Native(cmdr::Scenario{s.Mode()==8?13:4}) {
        sim.mMap=&map;sim.mRules=&rules;sim.mOccupancy=&space;
        sim.mArmies={nullptr,&game.enemy,&game.army};
        game.army.mVariable.mSets[2].Add(1);
        game.army.mRecon=&recon;
        game.enemy.mConstant.mIndex=1;
        local.AddType(spec.mSkirmishResourceType,ECON_ENERGY,.5f,-1.f);
        local.Credit(17,spec.mSkirmishResourceType,ECON_ENERGY);
        base.mResources=&local;
        actor.mVariable.mTransform28.position=cmdr::Vec(s.Center());
        types[0]->mBlueprintId=s.Name();
        actor.mCommandIL=&urgent;urgent.mUnit=&actor;actor.mDispatchIL=this;
        actor.mUnitVariable.mAbilities.resize(4);
        for (int i=0;i<4;++i) {
            auto& info=actor.mUnitVariable.mAbilities[i];
            abilities[i]=std::make_unique<RAbilityBlueprint>(s.Ability(i),&catalog);
            info.mBlueprint=abilities[i].get();
            info.mEnabled=s.Enabled(i);info.mActivated=s.Active();
            info.mBlueprint->mResourceId.mName=s.Ability(i);
            info.mBlueprint->mResource.mOnActivate.mSourceAmount=s.Cost();
        }
        for (U i=0;i<s.Count();++i) {
            auto& enemy=enemies[i];
            enemy.mArmy=&game.enemy;enemy.mSim=&sim;
            enemy.mConstant.mEntity.value=i+15;
            enemy.mConstant.mBlueprint=types[1].get();enemy.mVariable.mLayer=LAYER_Land;
            auto v=s.Spot(i);
            enemy.mVariable.mTransform28.position=cmdr::Vec(v);
            recon.mBlips.emplace(i+15,&blip);
            entries[i]=std::make_unique<SpatialEntry>(spatial,0x100,&enemy);
            entries[i]->Update({{v.x-.25f,v.y-.25f,v.z-.25f},{v.x+.25f,v.y+.25f,v.z+.25f}});
        }
    }
    void RunUses(Case s) {
        auto* root=platoon.mController.get();
        StartPlatoonAbilities(*root,actor);
        if (s.Mode()==6) actor.mSkirmishBase=nullptr;
        if (s.Mode()==7) actor.mVariable.mUnknown115=true;
        if (s.Mode()==8) Pending(1);
        auto* thread=root->mThread;
        while (auto* top=thread->mTaskTop) {
            if (top==root) break;
            auto* task=dynamic_cast<PlatoonUseAbilityTask*>(top);
            Check(task && task->mUnit.Get()==(s.Mode()==8?nullptr:&actor));
            std::printf("%s ",task->mAbility.c_str());
            Value(task->mRadius);Value(task->mThreshold);Value(task->mComparison);
            int result=task->Execute();
            Value(result);Value(task->mPhase);
            if (!result) {
                if (s.Mode()==9) actor.mVariable.mUnknown115=true;
                if (s.Mode()==11) for (auto& a:actor.mUnitVariable.mAbilities) a.mEnabled=false;
                Value(task->Execute());
            }
            Check(thread->PopTask());
        }
        Value(wakes);Value(urgent.mCommands.size());
        for (auto& item:urgent.mCommands) {
            auto* command=item.Get();
            Check(command && command->mData.Push());
            lua_getfield(game.L,-1,"AbilityId");
            std::printf("%s ",lua_tostring(game.L,-1));
            lua_pop(game.L,2);
            Value(command->mVariable.mTarget.mType);Value(command->mVariable.mTarget.mEntity.value);
            delete command;
        }
        Check(!lua_gettop(game.L));
    }
};
} // namespace power

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return power::Cases<power::Driver>(argc>1?std::atoi(argv[1]):720);
}
