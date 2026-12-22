#include "ClientManager.h"
#include "GameRules.h"
#include "IntelGrid.h"
#include "Sim.h"
#include "UIConsole.h"
#include "UserFrame.h"
#include "UserMesh.h"
#include "userintel_fixture.h"

namespace userintel {
using namespace Moho;
struct Native {
    UserEntity actors[8];
    UserEntityMap entities;
    UserEntityIndex index{entities};
    Native() {
        for (U i=0;i<8;++i) actors[i].mId={ids[i]};
    }
    void Show(U i) { index.Show(actors[i]); }
    void Hide(U i) { index.Hide(actors[i]); }
    void Kill(U i) { index.Kill(actors[i]); }
    void Track(U i) { index.Track(actors[i]); }
    void Untrack(U i) { index.Untrack(actors[i]); }
    U Find(U id) {
        auto it=entities.find(id);
        return it==entities.end() ? 0u : 1+U(it->second-actors);
    }
    U Hidden(U i) { return actors[i].mHidden; }
    U Links(U i) {
        U n=0;
        for (auto* p=actors[i].mWeakHead;p;p=p->mNext)
            Check(p->mOwner==&actors[i].mWeakHead && ++n<=2);
        return n;
    }
    U Members(UserSelection& members) {
        U mask=0,n=0;
        UserEntityIndex::Visit(members,[&](UserEntity& actor) {
            auto slot=U(&actor-actors);
            Check(slot<8 && members.at(&actor).Get()==&actor && ++n<=8);
            mask|=1u<<slot;
        });
        Check(n==members.size());
        return mask;
    }
    U Killed() { return Members(index.killed); }
    U Intel() { return Members(index.intel); }
};
struct Manager final : CClientManagerImpl {
    Manager() : CClientManagerImpl(0,0,false) {}
    void Broadcast(const CMessage&) override { std::abort(); }
};
struct Rules final : RRuleGameRules {
    int NextBlueprintOrdinal() override { return 1; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};

void FrameTransitions() {
    Manager manager;
    CMarshaller send(manager);
    CSimDriver driver(send);
    UserCommandDB commands(0);
    SimConsoleContext view;
    UserOrderContext orders(driver,commands,view);
    Rules rules;
    orders.rules=&rules;
    Sim sim;
    STIMap map(128,128);
    auto grid=std::make_shared<CIntelGrid>(map,2);
    UserMesh model,prop;
    model.body.emplace();
    prop.body.emplace();
    view.army=0;
    view.session=&driver;
    UserFrameReceiver receiver(orders,128,128);
    const EntId unitId{3},propId{0x2ff00004};
    UserEntity* original=nullptr;
    UIConsole::Session hooks(UIConsole::Get(),sim,view,[&](const UserEntity& entity)->UserMesh* {
        if (entity.mId.value==unitId.value) return &model;
        if (!original || &entity==original) return &prop;
        return nullptr;
    });
    auto update=[](SimFrame& frame,EntId id,EVisibilityMode mode) {
        auto& event=frame.mUpdates.mEntities.emplace_back();
        event.mId=id;
        event.mData.mVisibility=mode;
        event.mData.mLayer=LAYER_Land;
        event.mData.mTransform28.position=event.mData.mTransform44.position={2,0,2};
    };
    SimFrame first;
    first.mFocusArmy=0;
    first.mFogOfWar=true;
    auto& army=first.mNewArmies.emplace_back();
    army.mIndex=0;
    army.mGrids[0]=grid;
    first.mResearchDefinitions.emplace_back();
    first.mNewUnits.emplace_back().mEntity.mEntity=unitId;
    first.mNewEntities.emplace_back().mEntity=propId;
    update(first,unitId,VIZMODE_Intel);
    update(first,propId,VIZMODE_Intel);
    receiver.Apply(first);
    auto* unit=receiver.FindUnit(unitId);
    original=orders.entities.at(propId.value);
    Check(unit && original && !prop.body->shown && !model.body->shown);
    ScopedWeakPtr<UserEntity> old(original),contact(unit);

    // No fresh actor data. Unit flag changes must reach the existing mesh.
    SimFrame steady;
    steady.mFocusArmy=0;
    steady.mFogOfWar=true;
    unit->mUnitVariable.mMovement=ERuleBPUnitMovementType(1);
    unit->mFlags698=8;
    receiver.Apply(steady);
    Check(model.body->shown);
    unit->mFlags698=0;
    receiver.Apply(steady);
    Check(!model.body->shown);
    update(steady,unitId,VIZMODE_Always);
    receiver.Apply(steady);
    Check(model.body->shown);
    steady.mUpdates.mEntities.clear();
    model.body->shown=false;
    receiver.Apply(steady);
    Check(!model.body->shown);

    // A killed prop remains addressable through its weak link while the
    // cell is unseen. A new actor can take the same ID in the meantime.
    steady.mKilledProps.push_back(propId);
    receiver.Apply(steady);
    Check(!orders.entities.count(propId.value) && old.Get() && original->mHidden);
    steady.mKilledProps.clear();
    steady.mNewEntities.emplace_back().mEntity=propId;
    update(steady,unitId,VIZMODE_Intel);
    receiver.Apply(steady);
    auto* replacement=orders.entities.at(propId.value);
    Check(old.Get()==original && replacement!=original && !replacement->mHidden);
    steady.mNewEntities.clear();
    steady.mUpdates.mEntities.clear();
    grid->Cell(1,1)=1;
    steady.mHiddenEntities.push_back(unitId);
    receiver.Apply(steady);
    Check(!old.Get() && !contact.Get() && orders.entities.at(propId.value)==replacement);
    steady.mHiddenEntities.clear();
    receiver.Apply(steady);
    Check(receiver.Entries().size()==1);
}
} // namespace userintel
int main(int argc,char** argv) {
    userintel::FrameTransitions();
    return userintel::Run<userintel::Native>(argc,argv);
}
