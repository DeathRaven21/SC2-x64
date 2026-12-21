#include "freshscript.h"
#include "simorders_fixture.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CommandList.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/CommandCosts.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/SimOrderLua.h"
#include <windows.h>

namespace simorders {
using namespace Moho;
using armycreate::Show;
static void Play(Sim& s,const Trial& d) {
    auto& army=*s.mArmies.at(0);
    Unit* units[6]{};
    for (U j=0;j<d.count;++j) {
        auto* bp=dynamic_cast<RUnitBlueprint*>(s.mRules->AtOrdinal(j ? 1:0));
        Verify(bp);
        VTransform pose{{1,0,0,0},{d.x+float(5*j),d.spawnHeight,d.z}};
        auto* u=units[j]=s.mSpawn->CreateUnit({army,*bp,pose,int(d.layer)});
        Verify(u && u->mCommandQueue);
        u->GetAttributes().mValues[28]=j%2 ? 256.f:0.f;
        u->GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(d.caps[j]);
    }
    units[1]->mVariable.mUnknown115=(d.order-123)&64;
    {
        struct Temp final : CScriptObject {
            gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
            gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
        } temp;
        lua_getglobal(s.mLua,"expired");
        Verify(temp.Attach(LuaObject(s.mLua,-1)));
        lua_pop(s.mLua,1);
    }
    struct Silo final : IAiSiloBuild {
        U index=0;
        int Ammo(int) override { std::abort(); }
        bool Full(int) override { std::abort(); }
        const RWeaponBlueprint* WeaponBlueprint(int) override { std::abort(); }
        bool Build(int kind) override { Show(index);Show(U(kind));return false; }
    } mock[6];
    IAiSiloBuild* saved[6]{};
    for (U j=0;j<d.count;++j) {
        mock[j].index=j;
        saved[j]=units[j]->mSiloBuild;
        units[j]->mSiloBuild=j==2 && d.order%2 ? nullptr:&mock[j];
    }
    freshscript::Probe(s.mLua,d.silos);
    for (U j=0;j<d.count;++j) units[j]->mSiloBuild=saved[j];
    // The x86 pair loop counts down from size-1. Empty input is guarded on x64.
    freshscript::Probe(s.mLua,"assert(select('#',CoordinateAttacks({}))==0)");
    freshscript::Probe(s.mLua,d.probe);
    auto& actor=*units[1];
    auto& rider=*units[2];
    Verify(actor.mAttachedEntities.empty() && !rider.mParent.Get() && !rider.mUnit77C.Get());
    const U count=(d.order-123)%3;
    for (U k=0;k<count;++k) actor.mAttachedEntities.emplace_back(&rider);
    if (count) rider.mParent.Set(&actor);
    if (count && d.order%4) rider.mUnit77C.Set(&actor);
    freshscript::Probe(s.mLua,d.transport);
    rider.mUnit77C.Set(nullptr);
    rider.mParent.Set(nullptr);
    actor.mAttachedEntities.clear();
    // A temporary second army leaves the target neutral to the issuers.
    struct Neutral final : SimArmy {
        Sim* GetSim() const override { std::abort(); }
        CAiBrain* GetBrain() const override { std::abort(); }
        CArmyStats* GetStats() override { std::abort(); }
    } neutral;
    neutral.mConstant.mIndex=army.mConstant.mIndex+1;
    units[2]->mArmy=&neutral;
    freshscript::Probe(s.mLua,d.capture);
    units[2]->mArmy=&army;
    units[1]->mVariable.mUnknown115=false;
    freshscript::Probe(s.mLua,d.production);
    // The actors borrow an enabled or disabled ability for command selection.
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    RAbilityBlueprint bp{"base",&spec};
    bp.mResourceId.mName="alpha";
    for (U j=0;j<d.count;++j) {
        auto& entries=units[j]->mUnitVariable.mAbilities;
        Verify(entries.empty());
        entries.resize(1);
        entries[0].mBlueprint=&bp;
        entries[0].mName="slot";
        entries[0].mEnabled=d.Enabled(j);
    }
    freshscript::Probe(s.mLua,d.ability);
    for (U j=0;j<d.count;++j) {
        auto& list=units[j]->mCommandIL->mCommands;
        Show(U(list.size()));
        for (auto& link:list) {
            auto* c=link.Get();
            Verify(c);
            Show(U(c->mConstant.mId));Show(U(c->mVariable.mType));Show(U(c->mUnits.mMembers.size()));
            const auto& data=c->mConstant.mData;
            Show(U(data.size()));
            for (unsigned char ch:data) Show(ch);
            auto target=c->mTarget.Snapshot();
            Show(U(target.mType));Show(target.mEntity.value);
            for (float f:{target.mPosition.x,target.mPosition.y,target.mPosition.z}) Show(mapcosts::Bits(f));
        }
        units[j]->mUnitVariable.mAbilities.clear();
    }
    for (auto* unit:units) {
        if (!unit) continue;
        auto& queue=*unit->mCommandQueue;
        Show(U(queue.mCommands.size()));
        for (auto& weak:queue.mCommands) {
            auto* c=weak.Get();
            Verify(c);
            Show(U(c->mConstant.mId));Show(U(c->mVariable.mType));Show(U(c->mUnits.mMembers.size()));
            Show(c->mUnknown14A);
            Show(U(c->mConstant.mFormationId));
            if (c->mConstant.mFormationId!=-1) {
                const auto& q=c->mConstant.mOrientation;
                for (float f:{q.w,q.x,q.y,q.z,c->mConstant.mScale}) Show(mapcosts::Bits(f));
            }
            auto type=c->mVariable.mType;
            if (type==UNITCOMMAND_BuildMobile || type==UNITCOMMAND_BuildFactory || type==UNITCOMMAND_Upgrade) {
                Show(U(c->mConstant.mBlueprint->mBlueprintOrdinal));
                Show(U(c->mVariable.mCells.size()));
                for (auto cell:c->mVariable.mCells)
                    Show(U(std::uint16_t(cell.x))|(U(std::uint16_t(cell.z))<<16));
            }
            if (c->mVariable.mType==UNITCOMMAND_Script) {
                Show(U(c->mConstant.mData.size()));
                for (unsigned char ch:c->mConstant.mData) Show(ch);
            }
            Show(U(c->mLinked.size()));
            for (auto& link:c->mLinked) Show(U(link.Get()->mConstant.mId));
            auto target=c->mTarget.Snapshot();
            Show(U(target.mType));Show(target.mEntity.value);
            for (float f:{target.mPosition.x,target.mPosition.y,target.mPosition.z}) Show(mapcosts::Bits(f));
        }
    }
    for (U j=0;j<d.count;++j) {
        auto* u=units[j];
        auto& mask=u->GetAttributes().mCommandCaps;
        mask=ERuleBPUnitCommandCaps(unsigned(mask)|0x00340002u);
        if (j && (d.order+j)%2) u->mUnitVariable.mMovement=RULEUMT_SurfacingSub;
    }
    for (auto* code:{&d.control,&d.finish}) {
        freshscript::Probe(s.mLua,*code);
        for (auto* u:units) if (u) {
            const auto& commands=u->mCommandQueue->mCommands;
            Show(U(commands.size()));
            for (auto& entry:commands) Show(U(entry.Get()->mVariable.mType));
            auto* builder=u->mBuilder;
            Show(builder ? U(builder->Size()):0);
            if (builder) for (auto& weak:builder->Commands()) {
                auto* cmd=weak.Get();
                Show(U(cmd->mVariable.mType));Show(cmd->mUnknown14A);
                auto target=cmd->mTarget.Snapshot();
                Show(U(target.mType));Show(target.mEntity.value);
                for (float f:{target.mPosition.x,target.mPosition.y,target.mPosition.z}) Show(mapcosts::Bits(f));
            }
        }
    }
}
} // namespace simorders
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return freshscript::Cases<simorders::Trial,Moho::SimOrderLuaBindings>(argc,argv,simorders::Play);
}
