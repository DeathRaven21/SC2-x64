#include "platoon_carriers_fixture.h"
#include "ai_brain_lua.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Platoon.h"
#include "../src/moho/GameSort.h"
#include "../src/moho/PlatoonCarriers.h"
#include "../src/moho/Unit.h"
#include <windows.h>

namespace pcarr {
using namespace aibrain64;
struct Rules final : Catalog {
    EntityCategory heavy,normal,exp,empty;
    const EntityCategory& LookupCategory(const char* name) const override {
        return !std::strcmp(name,"EXPERIMENTAL")?exp:empty;
    }
    EntityCategory ParseCategory(const char* name) override {
        if (!std::strcmp(name,"TRANSPORTATION -EXPERIMENTAL")) return normal;
        Check(!std::strcmp(name,"TRANSPORTATION EXPERIMENTAL"));
        return heavy;
    }
};
gpg::Vector3 Vec(Point p) { return {p.x,p.y,p.z}; }
struct Native {
    Case test;
    EntityDB db;
    Sim sim;
    CAiBrain brain;
    Army army{brain,&sim};
    Rules rules;
    std::unique_ptr<RUnitBlueprint> types[actors];
    Unit units[actors];
    std::unique_ptr<CAiTransportImpl> transports[actors];
    CPlatoon pool,team;
    explicit Native(Case q) : test(q) {
        sim.mRules=&rules;sim.mEntities=&db;
        team.mSim=pool.mSim=&sim;
        team.mArmy=pool.mArmy=&army;
        pool.mUniqueName=q.HasPool()?"ArmyPool":"Other";
        army.mPlatoons={&pool,&team};
        for (int i=0;i<actors;++i) {
            auto& u=units[i];
            u.mVariable.mTransform28.position=Vec(q.Position(i));
            if (i>=q.Count()) continue;
            types[i]=std::make_unique<RUnitBlueprint>("unit",&rules);
            auto& bp=*types[i];
            bp.mBlueprintOrdinal=i+40;
            bp.mTransport.mStorageSlots=q.Slots(i);
            bp.mTransport.mStorageSize=q.Required(i);
            if (q.Heavy(i)) rules.exp.mSet.Add(i+40);
            if (q.Available(i)) (q.Heavy(i)?rules.heavy:rules.normal).mSet.Add(i+40);
            u.mSim=&sim;u.mArmy=&army;u.mConstant.mEntity.value=i+1;u.mConstant.mBlueprint=&bp;
            u.mVariable.mUnknown115=q.Dead(i);u.mUnitVariable.mPathMove=EPathMoveType(q.Move(i));
            if (q.Carrier(i)) {
                transports[i]=std::make_unique<CAiTransportImpl>(u);
                u.mTransport=transports[i].get();
            }
            if (i<q.Pool()) pool.Assign(u,SQUADCLASS_Unassigned);
            else team.Assign(u,SQUADCLASS_Support);
        }
    }
    ~Native() { army.mPlatoons.clear(); }
    void Sorted() {
        auto point=Vec(test.Goal());
        std::vector<Unit*> order;
        for (int i=0;i<test.SortCount();++i) order.push_back(units+i);
        Value(CarrierDistance{point}(order.front(),order.back()));
        auto sample=order;
        detail::GameSorter<decltype(order.begin()),CarrierDistance> sorter{{point}};
        int n=int(sample.size());
        for (int i=n/2;i-->0;) sorter.Sift(sample.begin(),i,n,sample[i]);
        for (auto* u:sample) Value(U(u-units));
        auto* last=sample.back();
        sample.back()=sample.front();
        sorter.Sift(sample.begin(),0,n-1,last);
        for (auto* u:sample) Value(U(u-units));
        // The standalone sort-heap entry receives an already-built heap.
        for (int size=n-1;size>1;--size) {
            auto* tail=sample[size-1];
            sample[size-1]=sample.front();
            sorter.Sift(sample.begin(),0,size-1,tail);
        }
        for (auto* u:sample) Value(U(u-units));
        int small=std::min(32,n);
        sample.assign(order.begin(),order.begin()+small);
        SortCarriers(sample,small,point);
        for (auto* u:sample) Value(U(u-units));
        SortCarriers(order,test.Budget(),point);
        for (auto* u:order) Value(U(u-units));
    }
    void Report(const UnitSet& list) {
        Value(U(list.mMembers.size()));
        for (auto* u:list.mMembers) Value(U(static_cast<Unit*>(u)-units));
    }
    void Select(int slots,int count) {
        UnitSet list;
        Value(SelectCarriers(army,list,slots,count,Vec(test.Goal())));
        Report(list);
    }
    void Team() {
        UnitSet list;
        Value(HasCarrierCapacity(team));Value(HasCarrierCapacity(pool));
        Value(SelectCarriers(team,list));
        Report(list);
        team.Assign(list,SQUADCLASS_Scout);
        Value(HasCarrierCapacity(team));
    }
};
} // namespace pcarr
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return pcarr::Run<pcarr::Native>(argc>1?std::atoi(argv[1]):512);
}
