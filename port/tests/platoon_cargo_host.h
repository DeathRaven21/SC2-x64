#pragma once
#include "platoon_order_host.h"
#include "platoon_cargo_fixture.h"
#include "../src/moho/PlatoonCargo.h"
#include "../src/moho/AiTransport.h"
#include "gpg/Log.h"

namespace pcargo {
using namespace aibrain64;
inline gpg::Vector3 Vec(Point p) { return {p.x,p.y,p.z}; }
struct CargoRules : porder::Rules {
    EntityCategory selected,normal,heavy,passengers;
    const EntityCategory& LookupCategory(const char* name) const override {
        if (!std::strcmp(name,"ALLUNITS")) return selected;
        return Rules::LookupCategory(name);
    }
    EntityCategory ParseCategory(const char* name) override {
        if (!std::strcmp(name,"TRANSPORTATION -EXPERIMENTAL")) return normal;
        if (!std::strcmp(name,"TRANSPORTATION EXPERIMENTAL")) return heavy;
        Check(!std::strcmp(name,"ALLUNITS -TRANSPORTATION"));
        return passengers;
    }
};
struct Carrier : IAiTransport {
    Case test{};
    int index=0,slots=0;
    bool IsTeleporter() const override { return false; }
    bool IsTerminus() const override { return false; }
    UnitSet GetCargo(bool) override { return {}; }
    bool CanLoad(const RUnitBlueprint*) const override { return true; }
    bool CanLoadUnit(Unit* unit) override {
        auto id=unit->GetId().value-1;
        Value(0xc000+index*16+id);
        return test.Loadable(index,int(id));
    }
    bool Teleport(gpg::Vector3) override { return false; }
    void ResetPickup() override {}
    int StorageSlots() const override { return slots; }
    int FreeSlots() const override { return slots-test.Used(index)-test.Reserved(index); }
};
struct Trace : gpg::LogTarget {
    Trace() { gpg::GetLogBuffer()->AddTarget(this); }
    ~Trace() override { gpg::GetLogBuffer()->RemoveTarget(this); }
    void OnMessage(int,const std::string& s,const std::vector<std::string>&,int) override {
        std::puts(s.c_str());
    }
};
struct Native : porder::Native {
    Case test;
    CargoRules rules;
    CPlatoon pool;
    Carrier ships[N];
    explicit Native(Case q) : porder::Native(Trial{11}),test(q) {
        sim.mRules=&rules;
        pool.mSim=&sim;pool.mArmy=&game.army;pool.mUniqueName="ArmyPool";
        game.army.mPlatoons={&platoon,&pool};
        for (int i=0;i<N;++i) {
            auto& u=units[i];
            if (q.Carrier(i)) {
                rules.carriers.mSet.Add(i+32);rules.normal.mSet.Add(i+32);
            } else rules.passengers.mSet.Add(i+32);
            if (q.Eligible(i)) rules.selected.mSet.Add(i+32);
            u.mVariable.mTransform28.position=Vec(q.Position(i));
            u.mVariable.mUnknown115=q.Dead(i);u.mVariable.mUnknown114=!q.Built(i);
            u.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(q.Allowed(i)?-1:0);
            types[i]->mTransport.mStorageSize=q.Required(i);
            u.mUnitVariable.mPathMove=q.Carrier(i)?PMT_Air:PMT_Land_Medium;
            if (q.Has(i)) {
                ships[i].test=q;ships[i].index=i;ships[i].slots=q.Slots(i);
                u.mTransport=&ships[i];
            }
            auto& owner=q.flight && q.Carrier(i)?pool:platoon;
            owner.Assign(u,ESquadClass(q.Squad(i)));
        }
    }
    ~Native() {
        platoon.mController.reset();
        game.army.mPlatoons.clear();
        for (auto& unit:units) unit.mTransport=nullptr;
    }
    void Commands(const CUnitCommandList& links) {
        Value(U(links.size()));
        for (auto& c:links) Value(c.Get()->mConstant.mId);
    }
    void Load() { Commands(LoadPlatoonTransports(platoon,rules.selected)); }
    void Unload(Point p) { Commands(UnloadPlatoonTransports(platoon,Vec(p))); }
    void Return(Point p) { ReturnPlatoonTransports(platoon,Vec(p)); }
    void Describe() {
        for (auto& u:units) {
            Value(platoon.Contains(u));Value(platoon.SquadOf(u));Value(pool.Contains(u));
        }
    }
};
} // namespace pcargo
