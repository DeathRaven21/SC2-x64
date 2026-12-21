#include "freshscript.h"
#include "scriptupgrade_fixture.h"
#include "../src/moho/UnitUpgradeLua.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/CommandQueue.h"

namespace scriptupgrade {
using namespace Moho;
static void Play(Sim& s,const Trial& t) {
    Unit* units[slots]{};
    for (U j=0;j<slots;++j) {
        auto* bp=dynamic_cast<RUnitBlueprint*>(s.mRules->AtOrdinal(t.Blueprint(j)));
        Verify(bp);
        VTransform pose{{1,0,0,0},{t.x+j*4,t.spawnHeight,t.z}};
        auto* unit=s.mSpawn->CreateUnit({*s.mArmies[0],*bp,pose,int(t.layer)});
        Verify(unit);
        units[j]=unit;
    }
    auto& a=*units[0];
    auto& b=*units[1];
    auto* army=s.mArmies[0];
    auto* pool=army->FindPlatoon("ArmyPool");
    Verify(pool);
    if (t.n&128) {
        auto* group=army->MakePlatoon("Upgrade","");
        group->Assign(a,ESquadClass(1+t.n%3));
    }
    Verify(a.mCommandQueue && b.mCommandQueue);
    CUnitCommand orders[6];
    for (U j=0;j<6;++j) {
        auto& cmd=orders[j];
        cmd.mConstant.mId=300+j;
        cmd.mConstant.mBlueprint=j==2?units[3]->GetUnitBlueprint():b.GetUnitBlueprint();
        if (j==2 && b.GetUnitBlueprint()==cmd.mConstant.mBlueprint) cmd.mConstant.mBlueprint=nullptr;
        cmd.mVariable.mType=EUnitCommandType(j==1 || j==2?29:2);
        auto& u=j==3 || j==5?b:a;
        if (j<4) u.mCommandQueue->Append(cmd);
        else if (u.mBuilder) u.mBuilder->Insert(cmd,-1);
    }
    s.mArmies[0]->mVariable.mUnknownB8=t.Visible();
    a.mUnitVariable.mFlags68[8]=t.n&1;
    b.mUnitVariable.mFlags68[8]=t.n&2;
    b.mUnitVariable.mFlags68[9]=false;
    b.mVariable.mUnknown116=false;
    a.mVariable.mUnknown1C[0]=t.Health();
    b.mVariable.mUnknown1C[1]=t.Maximum();
    a.mGuardState->position={t.Position(0),t.Position(1),t.Position(2)};
    a.mGuardState->escortPosition={t.Position(3),t.Position(4),t.Position(5)};
    for (U j=0;j<slots;++j) {
        if (t.Guard(j)<slots) units[j]->SetGuardTarget(units[t.Guard(j)]);
        if (t.Escort(j)<slots) units[j]->SetEscortTarget(units[t.Escort(j)]);
    }
    auto index=[&](Unit* u) {
        for (U i=0;i<slots;++i) if (u==units[i]) return i+1;
        return U(0);
    };
    for (unsigned k=0;k<2;++k) {
        freshscript::Probe(s.mLua,notify);
        Show(b.mUnitVariable.mFlags68[8]);
        Show(b.mUnitVariable.mFlags68[9]);
        Show(b.mVariable.mUnknown116);
        Show(Bits(b.mVariable.mUnknown1C[0]));
        for (auto& v:{b.mGuardState->position,b.mGuardState->escortPosition}) {
            Show(Bits(v.x));Show(Bits(v.y));Show(Bits(v.z));
        }
        for (auto* unit:units) {
            Show(index(unit->GuardTarget()));
            Show(index(unit->EscortTarget()));
            Show(U(unit->mGuards.mMembers.size()));
            Show(U(unit->mEscorts.mMembers.size()));
        }
        for (auto* unit:{&a,&b}) {
            ESquadClass squad{};
            auto* found=army->FindPlatoon(*unit,squad);
            Show(!found?0:found==pool?1:2);Show(U(squad));
            Show(U(unit->mCommandQueue->mCommands.size()));
            for (auto& cmd:unit->mCommandQueue->mCommands) Show(U(cmd.Get()->mConstant.mId));
            Show(bool(unit->mBuilder));
            if (auto* builder=unit->mBuilder) {
                Show(U(builder->Commands().size()));
                for (auto& cmd:builder->Commands()) Show(U(cmd.Get()->mConstant.mId));
            }
        }
        Show(U(s.mUnitUpgrades.size()));
        for (auto& ids:s.mUnitUpgrades) { Show(ids.first.value);Show(ids.second.value); }
    }
    for (auto* unit:{&a,&b}) {
        unit->mCommandQueue->Clear();
        if (unit->mBuilder) unit->mBuilder->ClearCommands();
    }
    for (auto* unit:units) { unit->SetGuardTarget(nullptr);unit->SetEscortTarget(nullptr); }
}
} // namespace scriptupgrade

int main(int argc,char** argv) {
    return freshscript::Cases<scriptupgrade::Trial,Moho::UnitUpgradeBindings>(argc,argv,scriptupgrade::Play);
}
