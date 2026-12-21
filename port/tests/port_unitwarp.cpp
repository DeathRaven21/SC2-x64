#include "ai_brain_lua.h"
#include "ai_occupancy.h"
#include "unitwarp_fixture.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/CommandDecoder.h"
#include "../src/moho/CommandGroups.h"
#include "../src/moho/CommandFerry.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/NavigationIndex.h"
#include "../src/moho/UnitTerrain.h"

namespace unitwarp {
using namespace Moho;
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Nav : CAiNavigatorLand {
    void AbortMove(bool b) override { Abort(b); }
};
struct Native final : aibrain64::Catalog,NavigationPlanner {
    Sim sim;
    buildcheck::World world;
    RUnitBlueprint bp{"test",this};
    CAiBrain brain;
    aibrain64::Army army{brain,&sim};
    EntityCategory categories[2];
    EntityDB db;
    U bits=0;
    mutable U queries=0;
    SimulationCommandSink sink{sim};
    CDecoder decode{sink,{},this};
    const EntityCategory& LookupCategory(const char* name) const override {
        U bit=unitlayer::Category(name);
        queries=queries*5+1+bit;
        return categories[(bits>>bit)&1];
    }
    Native() {
        sim.mRules=this;sim.mGroupPlanner=this;sim.mEntities=&db;
        sim.mConsole.mSender=255;sim.mConsole.mCheatsEnabled=true;
        bp.mBlueprintOrdinal=37;
        for (auto& c:categories) c.mHelper.mRules=this;
        categories[1].mSet.Add(37);
        Check(world.terrain.map.SetPlayableArea({0,0,dim,dim}));
    }
    void Test(const Input& t) {
        world.Begin(sim,bp,t);
        bp.mAltFootprint=world.terrain.alternate;
        bp.mAir.mCanFly=t.fly;
        bp.mAir.mStartTurnDistance=4;
        sim.mTick=int(t.tick);
        bits=t.categories;queries=0;
        Unit unit;
        unit.mSim=&sim;unit.mConstant.mBlueprint=&bp;
        unit.mArmy=t.army?&army:nullptr;
        army.mVariable.mUnknown10D=t.army==2;
        unit.mVariable.mUnknown117=t.alt;
        unit.mVariable.mLayer=ELayer(t.layer);
        unit.mUnitVariable.mUnknown20=t.tag;
        unit.GetAttributes().mValues[1]=t.offset;
        unit.mConstant.mEntity={18};
        Check(db.Index(unit));
        Nav nav;
        Agent a;
        a.mFlagsA0=1;
        a.mRadius=.75f;
        if (t.agent) ChangeAgentLayer(a,NavigationLayer(ELayer(t.layer)));
        unit.mNavigationAgent=t.agent?&a:nullptr;
        unit.mNavigator=t.navigator?&nav:nullptr;
        CUnitMotion m{unit};
        m.mSurfaceOffset=t.height;
        unit.mUnitMotion=t.mobileUnit?&m:nullptr;
        if (t.ferry) {
            unit.mVariable.mTransform28.position={t.previousX,0,t.pose[6]};
            Unit carrier{&sim};
            CUnitCommand cmd;
            cmd.mTarget=SCommandTarget(gpg::Vector3{t.pose[4],t.pose[5],t.pose[6]});
            CUnitCommandQueue q{&carrier};
            carrier.mCommandQueue=&q;q.mCommands.emplace_back(&cmd);
            CUnitFerryTask task;
            task.mUnit=&carrier;task.mSim=&sim;task.mUnknown24=9;task.mBeacon.Set(&unit);
            Check(task.Execute()==10);
            if (t.repeat) Check(task.Execute()==10);
            Raw(&task.mStart,3);
        } else {
            CMessage message{13};
            message.Append(t.packet+3,32);
            Check(decode.Decode(message));
            if (t.repeat) Check(decode.Decode(message));
        }
        Raw(&unit.mVariable.mTransform28,7);Raw(&unit.mVariable.mTransform44,7);
        Raw(&unit.mVariable.mUnknown60,1);
        Raw(&m.mDestination,3);Raw(&m.mDirection,3);Raw(&m.mSurface,1);
        Raw(&m.mLastIdleTick,1);Raw(&unit.mUnitVariable.mUnknown20,1);
        std::printf("%u,%d%d,%u,%x,",U(unit.mVariable.mLayer),m.mUnknown90,
                    !unit.mDirty.Empty(),unit.mTerrainType,queries);
        Raw(&a.mPosition.x,1);Raw(&a.mPosition.z,1);Raw(&a.mPosition.y,1);
        Raw(&a.mCell,1);Raw(&a.mDirection,2);Raw(&a.mHeading,1);
        std::printf("%u,%u",a.mPositionFlags,a.mUnknown56);
        if (a.mIndex) {
            for (U j=0;j<5;++j) if (a.mIndex==&Layer(j)) Plane(j);
            Raw(&a.mIndexCell,1);
            std::printf("B%u",a.mBucketId);
        }
        db.Unindex(unit);
        unit.mUnitMotion=nullptr;unit.mNavigationAgent=nullptr;unit.mNavigator=nullptr;
    }
};
} // namespace unitwarp
int main(int argc,char** argv) { return unitwarp::Run<unitwarp::Native>(argc,argv); }
