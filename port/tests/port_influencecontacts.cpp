#include "influence_host.h"
#include "influencecontacts_fixture.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/UnitBlueprint.h"
#include <windows.h>

namespace influence {
struct Rules : RRuleGameRules {
    EntityCategory command,extractors;
    mutable U queries=0;
    Rules() {
        command.mSet.Add(Ordinal(8));
        extractors.mSet.Add(Ordinal(11));
    }
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char* name) const override {
        ++queries;
        if (!std::strcmp(name,"COMMAND")) return command;
        Require(!std::strcmp(name,"MASSEXTRACTION"));
        return extractors;
    }
};
struct Army : SimArmy {
    Sim* sim=nullptr;
    Sim* GetSim() const override { return sim; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native : Map {
    Rules rules;
    Sim sim;
    STIMap terrain{cols*32,rows*32};
    EntityDB db;
    Army armies[nArmies];
    std::unique_ptr<RUnitBlueprint> bp[nTypes];
    ReconBlip events[nUnits];
    Native() {
        sim.mRules=&rules;
        sim.mMap=&terrain;
        sim.mEntities=&db;
        for (int i=0;i<nArmies;++i) {
            armies[i].sim=&sim;
            armies[i].mConstant.mIndex=i;
            sim.mArmies.push_back(armies+i);
        }
        auto& sets=armies[viewer].mVariable.mSets;
        sets[ALLIANCE_Ally].Add(0);
        sets[ALLIANCE_Enemy].Add(2);
        sets[ALLIANCE_Enemy].Add(3);
        for (int i=0;i<nTypes;++i) {
            bp[i]=std::make_unique<RUnitBlueprint>("sample",&rules);
            auto& b=*bp[i];
            b.mBlueprintOrdinal=Ordinal(i);
            b.mGeneral.mCapCost=Cost(i);
            b.mPhysics.mMotionType=ERuleBPUnitMovementType(Motion(i));
            b.mAir.mCanFly=Flies(i);
            b.mDefense.mAirThreatLevel=Air(i);
            b.mDefense.mSurfaceThreatLevel=Surface(i);
            b.mDefense.mEconomyThreatLevel=Economy(i);
        }
        for (int j=0;j<nUnits;++j) {
            auto& e=events[j];
            e.mConstant.mEntity={Id(j)};
            e.mConstant.mBlueprint=bp[j%nTypes].get();
            e.mPerArmy.resize(nArmies);
            Require(!e.Flag2(nArmies) && !e.Flag4(nArmies));
        }
        Init(sim,armies[viewer]);
        Require(InfluenceMapEntry{}.mId.value==0xf0000000);
        Require(map.mCells.size()==cols*rows);
        for (const auto& c:map.mCells)
            Require(c.mObserved.size()==nArmies && c.mAssigned.size()==nArmies && c.mDecay.size()==nArmies);
    }
    ~Native() {
        for (auto& e:events) db.Unindex(e);
        // An invalid army id is never dereferenced during a native update.
        Add(0x3ff00001,{0,2,3},1);
        map.Update();
        Require(!map.mLocations.count(0x3ff00001));
    }
    void DisableArmy(int i,bool v) { armies[i].mVariable.mUnknown160=v; }
    void Status(int j,bool hidden,bool dead,U layer,U flags) {
        auto& e=events[j];
        if (hidden) db.Unindex(e);
        else db.Index(e);
        e.mVariable.mLayer=ELayer(layer);
        e.mVariable.mUnknown115=dead;
        e.mPerArmy[viewer].mFlags=flags;
        Require(e.Flag2(viewer)==bool(flags&4) && e.Flag4(viewer)==bool(flags&16));
    }
    void Add(U id,Point p,int b) { map.Insert({id},Position(p),*bp[b]); }
    void Refresh(U id,Point p,int b) { map.Refresh({id},Position(p),*bp[b]); }
    void Erase(U id) { map.Remove({id}); }
    void Update() {
        map.Update();
        U digest[4]{};
        sim.mSync.Final(digest);
        for (auto v:digest) Show(v);
        Show(rules.queries);
    }
    int Count() { return int(map.mLocations.size()); }
    int Describe(int j) {
        auto it=map.mLocations.find(Id(j));
        if (it==map.mLocations.end()) return 0;
        auto index=it->second;
        auto& cell=map.mCells.at(index);
        auto e=cell.mEntries.at(Id(j));
        Require(map.mLocations.lower_bound(Id(j))==it && !map.mLocations.insert(*it).second);
        auto at=cell.mEntries.lower_bound(Id(j));
        Require(at!=cell.mEntries.end() && at->first==Id(j) && !cell.mEntries.insert(*at).second);
        Require(e.mId.value==Id(j) && e.mArmy==armies+j/12);
        Show(j);Show(index);Show(Bits(e.mPosition.x));Show(Bits(e.mPosition.y));Show(Bits(e.mPosition.z));
        Show((e.mBlueprint->mBlueprintOrdinal-7)/43);
        Show(e.mLayer);Show(e.mIdentified);Show(Bits(e.mScale));Show(e.mTicks);
        return 1;
    }
};
} // namespace influence

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return influence::Updates<influence::Native>(argc>1?std::atoi(argv[1]):512);
}
