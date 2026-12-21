#include "unitspeed_fixture.h"
#include "../src/moho/AiTransport.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"

namespace unitspeed {
using namespace Moho;
struct Driver {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    struct Transport : IAiTransport {
        bool IsTeleporter() const override { return false; }
        bool IsTerminus() const override { return false; }
        UnitSet GetCargo(bool) override { std::abort(); }
        bool CanLoad(const RUnitBlueprint*) const override { std::abort(); }
        void ResetPickup() override { std::abort(); }
        bool Teleport(gpg::Vector3) override { std::abort(); }
    } transport;
    struct Agent : NavigationAgent {
        void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
    } agent;
    std::shared_ptr<NavigationGroup> group=std::make_shared<NavigationGroup>();
    Unit units[5];
    Unit& u=units[0];
    Entity prop;
    CUnitMotion motion{u};
    std::unique_ptr<RUnitBlueprint> bp[5];
    void Begin(const Data& t) {
        for (U j=0;j<5;++j) {
            auto& p=bp[j];
            p=std::make_unique<RUnitBlueprint>("speed",&spec);
            auto& b=t.bodies[j];
            p->mSizeX=b.x;p->mSizeY=b.y;p->mSizeZ=b.z;p->mAverageDensity=b.density;
            units[j].mConstant.mBlueprint=p.get();
        }
        bp[0]->mAir.mMaxAirspeed=t.top;bp[0]->mAir.mCanFly=t.flying;
        bp[0]->mAir.mTurnSpeed=t.turn;bp[0]->mPhysics.mMaxSpeed=t.speed;
        u.mTransportLoad=t.cache;u.mUnknown9AF=t.air;
        u.mUnitMotion=t.motion ? &motion:nullptr;
        u.mTransport=t.transport ? &transport:nullptr;
        u.GetAttributes().mValues[2]=t.factor;
        u.mNavigationAgent=t.agent ? &agent:nullptr;
        u.mGuardState->goalMargin=-5;
        for (U j=0;j<t.count;++j)
            u.mAttachedEntities.emplace_back(j==2 ? &prop:static_cast<Entity*>(&units[j<2?j+1:j]));
        if (t.group) agent.mGroup=group;
        group->mFlags=3;
        group->mState.mSlots.resize(3);
        group->mState.mSlots[t.index].mUnknown2C=t.scale;
        agent.mSteering.mGroupIndex=t.index;
        agent.mSteering.mUnknown0C=t.steer;agent.mSteering.mUnknown20=t.rotate;
    }
    void Unload(bool refresh) {
        u.mAttachedEntities.clear();
        if (refresh) u.mTransportLoad=-1;
    }
    void Mass() { Show(Bits(u.TransportLoad()));Show(Bits(u.mTransportLoad)); }
    void Update() {
        u.UpdateSpeed();
        Show(Bits(u.mGuardState->goalMargin));Show(Bits(u.mTransportLoad));
        Show(group->mFlags);
        auto& s=agent.mSteering;
        for (auto f:{s.mUnknown08,s.mMaxSpeed,s.mUnknown1C,s.mTurnRate}) Show(Bits(f));
    }
};
} // namespace unitspeed
int main(int argc,char** argv) { return unitspeed::Run<unitspeed::Driver>(argc,argv); }
