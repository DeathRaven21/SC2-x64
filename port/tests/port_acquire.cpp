#include "../src/moho/AiBuilder.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandDispatch.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/Prop.h"
#include "../src/moho/RepairTarget.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "acquire_fixture.h"
extern "C" {
#include "lua.h"
}

namespace acquire {
using namespace Moho;
struct Rules : RRuleGameRules {
    EntityCategory categories[4];
    RUnitBlueprint associated{"a/b",this};
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char* name) const override { return categories[Category(name)]; }
    RUnitBlueprint* FindUnit(const RResId& key) override {
        bool found=key.mName=="a/b";Show(0xf0+found);
        return found?&associated:nullptr;
    }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Dispatch : IAiCommandDispatch { void Wake() override { Show(0xd0); } };
struct Native {
    const Data& d;
    ScriptState vm;
    Rules rules;
    Sim sim;
    CCommandDB commands{&sim};
    EntityDB entities;
    Army armies[2];
    Dispatch dispatch;
    SpatialDB db{64,64};
    STIMap map{64,64};
    gpg::BitArray2D mask{64,64};
    BuildOccupancy space{map,mask,mask,&db};
    std::unique_ptr<RUnitBlueprint> definitions[count];
    Unit actor[nUnits];
    Prop props[2];
    Entity* items[count];
    std::unique_ptr<SpatialEntry> entries[count];
    CUnitCommandQueue queue{actor};
    CAcquireRepairTargetTask task{nullptr,actor};
    CUnitCommand* created[2]{};

    static void Init() {}
    explicit Native(const Data& input) : d(input) {
        auto* L=sim.mLua=vm.Get();CScriptObject::Register(L);
        Check(!vm.Run(d.Scripts(),"@fixture"));
        for (U i=0;i<2;++i) {
            auto& a=armies[i];a.mConstant.mIndex=i;
            if (!i || d.Bit(0)) a.mVariable.mSets[1].Add(i);
            if (!i && d.enemy) a.mVariable.mSets[2].Add(1);
            lua_getglobal(L,i?"two":"one");
            Check(props[i].CScriptObject::Attach(LuaObject(L,-1)));lua_settop(L,0);
        }
        auto& a=armies[0].mVariable;
        a.mUnknown16C=d.Bit(1);a.mUnknown170=d.Bit(2)?7:30;a.mPoint164={32,32};
        sim.mMap=&map;sim.mRules=&rules;sim.mOccupancy=&space;sim.mEntities=&entities;
        sim.mCommandManager=&commands;
        rules.associated.mPhysics.mMotionType=d.canLoad?RULEUMT_Land:RULEUMT_None;
        for (U i=0;i<count;++i) {
            auto* e=items[i]=i<nUnits?static_cast<Entity*>(actor+i):props+i-nUnits;
            definitions[i]=std::make_unique<RUnitBlueprint>("candidate",&rules);
            auto& bp=*definitions[i];bp.mBlueprintOrdinal=32+i;
            e->mConstant.mBlueprint=&bp;e->mConstant.mEntity.value=Id(i);e->mSim=&sim;
            for (U j=0;j<4;++j) if (d.categories[j]>>i&1) rules.categories[j].mSet.Add(32+i);
            if (i<nUnits) {
                auto& unit=actor[i];
                bp.mBuild.mRepairTargetCheckInterval=d.delay;
                bp.mPhysics.mSkirtSizeX=d.size[i][0];bp.mPhysics.mSkirtSizeZ=d.size[i][1];
                bp.mFootprint.mSizeX=2;bp.mFootprint.mSizeZ=3;bp.mEconomy.mMaxBuildDistance=2;
                unit.mArmy=armies+d.team[i];
                auto& attr=unit.GetAttributes();attr.mValues[18]=d.reach;
                attr.mCommandCaps=ERuleBPUnitCommandCaps(d.caps);attr.mUnknownB6=!d.Has(i,8);
                unit.mUnitVariable.mUnknown18=d.weights[i];
                auto& state=unit.mVariable;
                state.mUnknown18=d.Has(i,0)?2:0;state.mUnknown114=d.Has(i,1);
                state.mUnknown115=i?d.Has(i,2):d.dying;
                if (d.Has(i,3)) unit.mRelatedUnit.Set(actor);
                if (i) unit.mUnitVariable.mUnknown20=(std::uint64_t(d.Has(i,4))<<54)|
                                                   (U(d.Has(i,5))<<15)|(U(d.Has(i,6))<<17);
                if (!i && d.stopped) unit.mUnitVariable.mUnknown20=1ll<<(d.Bit(4)?16:45);
                std::memcpy(state.mUnknown1C,d.hp[i],8);
                state.mUnknown64=d.Has(i,7)?.7f:1.f;
            } else if (i==nUnits+1 && d.Bit(5)) {
                e->mVariable.mLayer=LAYER_Air;
            }
            Check(entities.Index(*e));
            auto p=e->mVariable.mTransform28.position={d.pos[i][0],d.pos[i][1],d.pos[i][2]};
            entries[i]=std::make_unique<SpatialEntry>(db,i<nUnits?0x100:0x200,e);
            entries[i]->Update({p,p+gpg::Vector3{1,1,1}});
        }
        actor->mCommandQueue=&queue;actor->mDispatch=&dispatch;
        if (d.attached) actor->mParent.Set(actor+1);
        if (d.Bit(6)) actor->mUnit77C.Set(actor+1);
    }
    void Survey() {
        CAcquireRepairTargetTask blank;
        Check(!blank.mUnit && !blank.mReclaiming);
        for (U i=0;i<nUnits;++i) Check(actor[i].mUnitVariable.mUnknown18==d.weights[i]);
        Show(IsRepairTarget(nullptr));Show(IsReclaimTarget(nullptr,rules));
        for (auto& u:actor) Show(IsRepairTarget(&u));
        for (auto& p:props) Show(IsReclaimTarget(&p,rules));
        Check(!lua_gettop(vm.Get()));
    }
    void Tick(U pass) {
        for (U i=1;i<nUnits;++i) {
            auto& s=actor[i].mVariable;
            s.mUnknown1C[0]=d.Healthy(pass)?s.mUnknown1C[1]:d.hp[i][0];
            s.mUnknown64=d.Healthy(pass)?1.f:d.Has(i,7)?.7f:1.f;
        }
        Show(task.Execute());Show(task.mReclaiming);Show(U(queue.mCommands.size()));
        Show(sim.mCommandSequence);
        auto* cmd=queue.Front();
        if (cmd) {
            auto& v=cmd->mVariable;
            Show(v.mType);Show(v.mTarget.mEntity.value);
            SUnitCommand order(v.mType);order.mTarget=v.mTarget;
            CommandUnits selection;selection.Insert(actor);
            Show(UNIT_CanIssueCommand(order,*actor,true,selection));
            selection.Insert(actor+1);
            Show(UNIT_CanIssueCommand(order,*actor,true,selection));
            if (!pass || created[0]!=cmd) created[pass]=cmd;
        }
    }
    void Finish() {
        queue.Clear();
        for (auto* p:created) delete p;
        Check(commands.mCommands.empty());
        U state[4]{};sim.mSync.Final(state);
        for (U x:state) Show(x);
    }
};
} // namespace acquire
int main(int argc,char** argv) { return acquire::Cases<acquire::Native>(argc,argv); }
