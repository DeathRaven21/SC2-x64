#include "localclient_native.h"
#include "wreck_session.h"
#include "freshreclaim_fixture.h"

namespace freshreclaim {
static void Play(Sim& s,const Scene& d) {
    using armycreate::Show;
    Install(s,d);
    auto& army=*s.mArmies.at(0);
    auto spawn=[&](int ordinal,float x,float y) {
        auto* bp=dynamic_cast<RUnitBlueprint*>(s.mRules->AtOrdinal(ordinal));
        Verify(bp);
        auto* u=s.mSpawn->CreateUnit({army,*bp,{{1,0,0,0},{x,y,d.z}},1});
        Verify(u);
        return u;
    };
    auto* target=spawn(0,d.x,d.spawnHeight);
    auto id=target->GetId();
    freshscript::Model mesh(target,"/test/mesh.scm");
    auto* builder=spawn(1,d.x+d.distance,0);
    Verify(builder->mBuilder && target->GetAttributes().mUnknownB4);
    freshscript::Probe(s.mLua,d.probe);
    LocalClient client(s);
    BVIntSet selected;
    selected.Add(builder->GetId().value);
    SUnitCommand order(UNITCOMMAND_Reclaim);
    order.mId=d.order;
    order.mTarget=SCommandTarget(target).Snapshot();
    client.send.IssueCommand(selected,order,true,false);
    for (U tick=0;tick<d.TickLimit();++tick) {
        client.Advance();
        client.ShowState();
        auto* actor=s.mEntities->Find(id);
        auto* prop=s.mEntities->Find(EntId{0x2ff00000});
        auto& cash=army.GetEconomy()->mTotals.mValues[0];
        bool queued=builder->mCommandQueue->Front()!=nullptr;
        Show(queued);Show(mapcosts::Bits(cash.mEnergy));Show(mapcosts::Bits(cash.mMass));
        Show(actor ? mapcosts::Bits(actor->mVariable.mUnknown1C[0]):U(-1));
        Show(prop ? mapcosts::Bits(prop->mVariable.mUnknown64):U(-1));
        Show(actor ? U(actor->mVariable.mUnknown115)+2*actor->mUnknown1A1+4*actor->mUnknown1A2:U(-1));
        Show(mapcosts::Bits(builder->GetPosition().x));Show(mapcosts::Bits(builder->GetPosition().z));
        freshscript::Probe(s.mLua,sample);
        if (!queued) {
            Verify(bool(actor) && actor->mVariable.mUnknown115!=d.rejected);
            Verify(bool(prop)==d.ExpectWreck());
            return;
        }
    }
    std::fprintf(stderr,"reclaim timeout at %u\n",(d.order-123)/2);
    Verify(false);
}
} // namespace freshreclaim

int main(int argc,char** argv) {
    freshreclaim::Inputs(argc,argv);
    return freshscript::Cases<freshreclaim::Scene,wreckage::Forms>(argc,argv,freshreclaim::Play);
}
