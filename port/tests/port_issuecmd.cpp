#include "../src/moho/IssueCommand.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CommandDispatch.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/AiTransport.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "issuecmd_fixture.h"

namespace issuecmd {
using namespace Moho;
struct Rules : RRuleGameRules {
    EntityCategory categories[4];
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char* name) const override {
        return categories[Category(name)];
    }
};
struct Transport : IAiTransport {
    bool allowed=false;
    U index=0;
    bool CanLoad(const RUnitBlueprint* bp) const override {
        Check(bp && unsigned(bp->mBlueprintOrdinal)==Ordinal(passenger)); Show(0xb00+index);
        return allowed;
    }
    bool Teleport(gpg::Vector3) override { std::abort(); }
    bool IsTeleporter() const override { std::abort(); }
    bool IsTerminus() const override { std::abort(); }
    UnitSet GetCargo(bool) override { std::abort(); }
    void ResetPickup() override { std::abort(); }
};
static const Data* data;
static bool Accept(const SUnitCommand& order,Unit& unit,bool clear,CommandUnits selection) {
    Show(U(selection.mMembers.size()));
    for (auto* e:selection.mMembers) Show(e->mConstant.mEntity.value);
    selection.mMembers.ResetStorage();
    return data->Accept(unit.GetId().value,clear,order.mType);
}
struct Dispatch : IAiCommandDispatch {
    void Wake() override { Show(0xd00); }
};
struct Native {
    Dispatch dispatch;
    ScriptState vm;
    Rules rules;
    Sim sim;
    EntityDB entities;
    CCommandDB db{&sim};
    std::unique_ptr<RUnitBlueprint> blueprints[count];
    Unit actors[count];
    Transport transports[count];
    CUnitCommand seeds[count];
    CUnitCommandQueue queues[count],other[count];
    CommandUnits units;
    SUnitCommand order;
    Native(const Data& d) {
        data=&d;
        CScriptObject::Register(vm.Get());
        sim.mLua=vm.Get();sim.mCommandManager=&db;sim.mRules=&rules;sim.mEntities=&entities;
        order.mType=EUnitCommandType(d.type);order.mId=int(d.number);order.mUnknown08=int(d.insert);
        order.mTarget.mEntity.value=Id(passenger);
        for (U i=0;i<count;++i) {
            auto& unit=actors[i];unit.mSim=&sim;unit.mDispatch=unit.mAlternateDispatch=&dispatch;unit.mConstant.mEntity.value=Id(i);
            auto& bp=blueprints[i];bp=std::make_unique<RUnitBlueprint>("unit",&rules);
            bp->mBlueprintOrdinal=int(Ordinal(i));unit.mConstant.mBlueprint=bp.get();
            for (U k=0;k<4;++k) if ((d.mask[k]>>i)&1) rules.categories[k].mSet.Add(Ordinal(i));
            unit.mVariable.mTransform28.position={d.x[i],0,d.z[i]};
            unit.mVariable.mUnknown114=(d.building>>i)&1;
            unit.mVariable.mUnknown115=(d.dead>>i)&1;
            unit.mUnitVariable.mUnknown20=(d.states>>(i*2)&3)<<2;
            if (d.motion) unit.mUnitMotion=reinterpret_cast<CUnitMotion*>(&unit);
            auto& transport=transports[i];transport.allowed=(d.allowed>>i)&1;transport.index=i;
            if (!(d.blocked>>i&1)) unit.mTransport=&transport;
            auto& q=queues[i];q.mUnit=&unit;q.ResetDirty();
            auto& alt=other[i];alt.mUnit=&unit;alt.ResetDirty();unit.mAlternateQueue=&alt;
            if (!(d.absent>>i&1)) unit.mCommandQueue=&q;
            if (d.alternate) std::swap(unit.mCommandQueue,unit.mAlternateQueue);
            seeds[i].mConstant.mId=seedId;seeds[i].mVariable.mType=UNITCOMMAND_Move;
            if (d.sizes[i]) {
                q.mCommands.resize(d.sizes[i],ScopedWeakPtr<CUnitCommand>(seeds+i));
            }
            if (i!=passenger) units.Insert(&unit);
            else if (d.registered) Check(entities.Index(unit));
        }
    }
    void Run() {
        auto issue=data->alternate ? UNIT_IssueAlternateCommand : UNIT_IssueCommand;
        auto* c=issue(sim,order,units,data->clear,Accept);
        Show(c!=nullptr);Show(U(db.mCommands.size()));Show(sim.mCommandSequence);
        for (U i=0;i<count;++i) {
            auto& q=queues[i];
            Show(q.Dirty());Show(other[i].Dirty());Show(U(q.mCommands.size()));
            Show(q.Front() && q.Front()==c);Show(q.Back() && q.Back()==c);
        }
        Check(units.mMembers.size()==passenger);
        if (c) {
            Show(c->mConstant.mId);
            for (auto* e:c->mUnits.mMembers) Show(e->mConstant.mEntity.value);
            for (auto& q:queues) q.Clear();
            delete c;
        }
        Check(db.mCommands.empty());
        for (int id:db.mRemoved) Show(id);
        U digest[4]{};sim.mSync.Final(digest);
        for (auto x:digest) Show(x);
    }
};
} // namespace issuecmd

int main(int argc,char** argv) { return issuecmd::Cases<issuecmd::Native>(argc,argv); }
