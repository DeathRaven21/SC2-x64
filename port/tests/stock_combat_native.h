#pragma once
#include "stock_skirmish_native.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/ResearchCommand.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/Shield.h"
#include "../src/moho/Projectile.h"

namespace stockcombat {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;

inline Unit& Spawn(Sim& sim,const char* name,const char* type,int army,float x,float z) {
    char command[192];
    std::snprintf(command,sizeof command,"%s=assert(CreateUnit('%s',%d,%.9g,%.9g,%.9g))",
                  name,type,army,x,sim.mMap->TerrainSample(x,z),z);
    Script(sim.mLua,command);
    lua_getglobal(sim.mLua,name);
    auto* unit=Unit::Require(sim.mLua,-1);
    lua_pop(sim.mLua,1);
    Require(unit && !unit->IsDead() && unit->GetUnitBlueprint()->mBlueprintId==type,"test unit");
    return *unit;
}

inline void Experimental(Sim& sim,freshproduction::LocalClient& client) {
    stockskirmish::PublishFrames(sim,client);
    auto& factory=Spawn(sim,"gantry","uub0011",1,780,331);
    ScopedWeakPtr<Unit> owner(&factory);
    auto& economy=*sim.mArmies[0]->GetEconomy();
    // A funded gantry isolates the paid production path from the opening
    // economy. The experimental itself must come from a queued build.
    economy.Give({2800,850,20},true);
    for (int i=0;i<30;++i) client.Advance();
    auto& army=*sim.mArmies[0];
    auto* plan=sim.mRules->FindUnit(RResId("uux0101"));
    Require(plan && !factory.CanBuild(*plan),"experimental research gate");
    auto research=economy.mTotals.mValues[0].mResearch;
    unsigned seq=0;
    for (auto tech:{"ULB_RANGE","ULU_ARTILLERY","ULU_FATBOY"}) {
        auto id=army.ResearchId(tech);
        Require(id!=~0u,"experimental prerequisite");
        SResearchCommand buy(id,1);
        buy.mId=ResearchCmdId::Make(0,seq++);
        buy.mUnknown04=0;
        client.send.IssueResearchCommand(buy,false);
        for (int n=0;n<50 && !army.HasResearchedTechnology(tech);++n) client.Advance();
        std::printf("research %s at %d points %.4f can build %d\n",tech,int(sim.mTick),
                    economy.mTotals.mValues[0].mResearch,int(factory.CanBuild(*plan)));
        Require(army.HasResearchedTechnology(tech),"experimental research completion");
    }
    Require(factory.CanBuild(*plan) && std::fabs(research-economy.mTotals.mValues[0].mResearch-13)<.2f,
            "researched Fatboy II");
    auto idle=economy.mTotals.mValues[1];
    auto balance=economy.mTotals.mValues[0];
    float spentMass=0,spentEnergy=0;
    Script(sim.mLua,"IssueBuildFactory({gantry},'uux0101',1)");
    Require(factory.mCommandQueue && factory.mCommandQueue->Front(),"gantry order");
    ScopedWeakPtr<Unit> vehicleRef;
    Unit* vehicle=nullptr;
    bool queued=false,partial=false;
    int release=0;
    for (int n=0;n<2000;++n) {
        client.Advance();
        Require(owner.Get() && (!vehicle || vehicleRef.Get()),"vehicle lost in production");
        auto* command=factory.mCommandQueue->Front();
        queued|=command && command->mVariable.mType==UNITCOMMAND_BuildFactory;
        if (n<=1) {
            balance.mMass+=idle.mMass;
            balance.mEnergy+=idle.mEnergy;
            spentMass=balance.mMass-economy.mTotals.mValues[0].mMass;
            spentEnergy=balance.mEnergy-economy.mTotals.mValues[0].mEnergy;
        }
        if (!vehicle) for (auto& [id,e]:sim.mEntities->ArmyRange(0)) {
            auto* u=e?e->AsUnit():nullptr;
            if (u && !u->IsDead() && u->GetUnitBlueprint()->mBlueprintId=="uux0101") {
                vehicle=u;
                vehicleRef.Set(vehicle);
                break;
            }
        }
        if (n==1 || n%500==499) {
            auto& cash=economy.mTotals.mValues[0];
            std::printf("gantry %d queue %d vehicle %d stored %.3f %.3f\n",int(sim.mTick),
                        int(queued),int(vehicle!=nullptr),cash.mMass,cash.mEnergy);
        }
        if (!vehicle) continue;
        if (vehicle->IsBeingBuilt()) partial=true;
        else if (!vehicle->mParent.Get() && !command) {
            release=sim.mTick;
            break;
        }
    }
    std::printf("experimental release %d mass %.4f energy %.4f\n",release,spentMass,spentEnergy);
    Require(std::fabs(spentMass-600)<.001f && std::fabs(spentEnergy-2350)<.001f,"experimental cost");
    Require(queued && partial && release && vehicle && !vehicle->IsDead(),"mobile experimental deployment");
    Require(vehicle->WeaponByLabel("MainTurret01") && vehicle->Table().Push(),"experimental weapon");
    lua_setglobal(sim.mLua,"vehicle");
    auto& goal=Spawn(sim,"victim","uub0801",2,850,340);
    Script(sim.mLua,"IssueAttack({vehicle},victim)");
    ScopedWeakPtr<Unit> victim(&goal);
    auto& hp=goal.mVariable.mUnknown1C;
    int fired=0,impact=0;
    for (int n=0;n<540;++n) {
        auto before=hp[0];
        client.Advance();
        Require(victim.Get() && vehicleRef.Get() && !goal.IsDead() && !vehicle->IsDead(),"experimental engagement");
        for (auto& [id,e]:sim.mEntities->Entries()) {
            auto* p=dynamic_cast<Projectile*>(e);
            if (!p || p->Launcher()!=vehicle || p->mUnknown1A1 || p->mDamage<300) continue;
            Require(p->mDamage==300 && std::string(p->GetBlueprintId())==
                    "/projectiles/uef/ucannonshell03/ucannonshell03_proj.bp","main weapon projectile");
            if (!fired) {
                fired=sim.mTick;
                std::printf("experimental fired %d projectile %s damage %.1f\n",
                            fired,p->GetBlueprintId(),p->mDamage);
            }
        }
        if (before-hp[0]>=290) {
            impact=sim.mTick;
            std::printf("experimental impact %d health %.2f -> %.2f\n",impact,before,hp[0]);
            break;
        }
    }
    Require(fired>release && impact>fired && !lua_gettop(sim.mLua),"experimental main shell damage");
}

// The local client sends one formation move, with a placed factory
// between the group and its goal. Keep each unit's identity in the trace.
inline void Formation(Sim& sim,freshproduction::LocalClient& client) {
    stockskirmish::PublishFrames(sim,client);
    auto& factory=Spawn(sim,"obstacle","uub0001",1,848,340);
    constexpr int count=6;
    Unit* units[count]{};
    BVIntSet selected;
    for (int i=0;i<count;++i) {
        auto name="tank"+std::to_string(i);
        auto& u=Spawn(sim,name.c_str(),"uul0101",1,823.f+4.f*(i/3),336.f+4.f*(i%3));
        selected.Add(u.GetId().value);
        units[i]=&u;
    }
    for (int n=0;n<20;++n) client.Advance();
    gpg::Vector3 goal{871,0,340};
    goal.y=sim.mMap->TerrainSample(goal.x,goal.z);
    SUnitCommand order(UNITCOMMAND_FormMove);
    order.mId=196;
    order.mTarget={STITARGET_Position,{0xf0000000u},goal};
    order.SetFormation(0,{1,0,0,0},1);
    client.send.IssueCommand(selected,order,true,false);
    bool moving[count]{},passed[count]{};
    int arrival[count]{};
    unsigned arrived=0;
    auto center=factory.GetPosition();
    float nearest=1000,closest=1000;
    for (int n=0;n<800 && arrived<count;++n) {
        client.Advance();
        for (int i=0;i<count;++i) {
            auto& u=*units[i];
            auto* c=u.mCommandQueue->Front();
            if (c && c->mVariable.mType==UNITCOMMAND_FormMove) moving[i]=true;
            auto p=u.GetPosition();
            nearest=std::min(nearest,std::hypot(p.x-center.x,p.z-center.z));
            for (int j=0;j<i;++j) {
                auto q=units[j]->GetPosition();
                closest=std::min(closest,std::hypot(p.x-q.x,p.z-q.z));
            }
            if (!passed[i] && p.x>center.x) {
                passed[i]=true;
                std::printf("formation crossing %d tick %d at %.4f %.4f\n",i,int(sim.mTick),p.x,p.z);
            }
            if (moving[i] && !c && !arrival[i]) {
                arrival[i]=sim.mTick;
                ++arrived;
                std::printf("formation arrival %d tick %d at %.4f %.4f\n",i,arrival[i],p.x,p.z);
            }
            if (n%10==0) std::printf("path %d %d %.6f %.6f\n",int(sim.mTick),i,p.x,p.z);
        }
    }
    float spacing=1000;
    for (int i=0;i<count;++i) {
        auto& u=*units[i];
        auto p=u.GetPosition();
        std::printf("formation end %d at %.5f %.5f reached %d order %d\n",
                    i,p.x,p.z,arrival[i],int(bool(u.mCommandQueue->Front())));
        for (int j=0;j<i;++j) {
            auto q=units[j]->GetPosition();
            spacing=std::min(spacing,std::hypot(p.x-q.x,p.z-q.z));
        }
    }
    std::printf("formation group %u spacing %.4f closest %.4f obstacle %.4f\n",
                arrived,spacing,closest,nearest);
    Require(arrived==count && spacing>1 && closest>.8f && nearest>2,
            "formation completion and collision clearance");
    for (int i=0;i<count;++i) {
        auto p=units[i]->GetPosition();
        Require(passed[i] && !units[i]->IsDead() && !units[i]->mCommandQueue->Front() &&
                std::hypot(p.x-goal.x,p.z-goal.z)<10,"formation individual goal");
    }
    Require(!lua_gettop(sim.mLua),"formation script stack");
}

inline void Defense(Sim& sim,freshproduction::LocalClient& client) {
    stockskirmish::PublishFrames(sim,client);
    auto& owner=Spawn(sim,"generator","uub0202",1,842,340);
    auto& station=Spawn(sim,"station","uub0801",1,833,348);
    ScopedWeakPtr<Unit> base(&owner),shielded(&station);
    for (int n=0;n<40;++n) client.Advance();
    Require(base.Get() && shielded.Get(),"defense setup");
    Shield* field=nullptr;
    for (auto& [id,e]:sim.mEntities->Entries())
        if (auto* shield=dynamic_cast<Shield*>(e);shield && shield->mOwner.Get()==&owner) field=shield;
    Require(field && field->mActive,"stock generator field");
    ScopedWeakPtr<Entity> active(field);
    auto& hp=field->mVariable.mUnknown1C;
    auto& target=station.mVariable.mUnknown1C;
    std::printf("field %d health %.2f regen %.2f station %.2f\n",
                int(sim.mTick),hp[0],hp[2],target[0]);
    Require(hp[0]==hp[1] && hp[1]==10000 && target[0]==target[1],"full field and station");
    Spawn(sim,"gunOne","uux0101",2,785,335);
    Script(sim.mLua,"IssueAttack({gunOne},station)");
    int hit=0,broken=0,leak=0,restored=0,shots=0;
    for (int n=0;n<2400;++n) {
        client.Advance();
        Require(base.Get() && active.Get() && !owner.IsDead(),"generator destroyed");
        Require(shielded.Get(),"station removed");
        Require(!station.IsDead(),"research station destroyed");
        Require(!lua_gettop(sim.mLua),"shield script stack");
        shots=std::max(shots,int(Projectile::InstanceCount()));
        if (n%200==100)
            std::printf("field tick %d peak projectiles %d health %.2f station %.2f active %d\n",
                        int(sim.mTick),shots,hp[0],target[0],int(field->mActive));
        if (hp[0]<hp[1] && !hit) {
            hit=sim.mTick;
            std::printf("shield hit %d health %.2f station %.2f\n",hit,hp[0],target[0]);
        }
        if (!field->mActive && !broken) {
            broken=sim.mTick;
            // Stop further salvos. The shells already in flight continue.
            Script(sim.mLua,"gunOne:Destroy()");
            Require(field->mReactivateTick==unsigned(broken+400) && hp[0]==0,"shield recharge timer");
            std::printf("shield down %d health %.2f recharge %u\n",broken,hp[0],field->mReactivateTick);
        }
        if (!leak && target[0]<target[1]) {
            leak=sim.mTick;
            std::printf("station damage %d health %.2f\n",leak,target[0]);
            Require(broken && broken<=leak,"protected unit took damage before shield break");
        }
        if (broken && field->mActive) {
            restored=sim.mTick;
            std::printf("shield up %d health %.2f elapsed %d\n",restored,hp[0],restored-broken);
            break;
        }
    }
    Require(shots>0 && !Projectile::InstanceCount() && hit && broken>hit && leak &&
            restored>leak && restored-broken==400 && hp[0]==hp[1],
            "shield damage, break and recharge");
}
} // namespace stockcombat
