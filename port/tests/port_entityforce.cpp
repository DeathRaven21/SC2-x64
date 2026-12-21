#include "ai_brain_lua.h"
#include "entityforce_fixture.h"
#include "../src/moho/EntityForceLua.h"
#include "../src/moho/EntityLua.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/NavigationIndex.h"
#include "../src/moho/PhysBody.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/UnitReferences.h"

namespace entityforce {
using namespace aibrain64;
struct Agent : NavigationAgent {
    void JoinGroup(const std::weak_ptr<NavigationGroup>&) override { std::abort(); }
};
struct Native : Host {
    Vm game{*this};
    EntityLuaBindings entities{game.groups};
    EntityForceBindings methods{game.groups,&sim};
    Agent agents[Count];
    NavigationPlanner planner;
    Unit actor;
    ReconBlip blip;
    SPhysConstants physics;
    std::unique_ptr<SPhysBody> detached[2];
    SPhysBody* bodies[2]{};

    Native() {
        UNIT_RegisterReferences();
        gpg::SER_RunHelpers();
        game.Describe("AddAgentConstantForce","moho.entity_methods",true);
        game.Initialize(init);
        Check(actor.CScriptObject::Attach(Global(game.L,"actor")));
        Check(blip.CScriptObject::Attach(Global(game.L,"blip")));
        blip.mSource.Set(&actor);
        blip.mSpatial=std::make_unique<EntitySpatialState>();
        actor.mArmy=&game.army;
        actor.mVariable.mTransform28.position=blip.mVariable.mTransform28.position={40,0,40};
        for (U j=0;j<3;++j)
            for (U k=0;k<64;++k)
                if (members[j][k>>5]&(1u<<(k&31))) game.army.mVariable.mSets[j].Add(k);
        sim.mGroupPlanner=&planner;
        for (U i=0;i<Count;++i) {
            auto& a=agents[i];
            a.mRadius=.25f;
            a.mFlagsA0=1;
            a.mIndexMask=masks[i];
            a.StorePosition({x[i],0,z[i]});
            planner.ChangeAgentLayer(a,0);
        }
    }
    ~Native() { sim.mGroupPlanner=nullptr; }
    void Prepare(const Case& c) {
        for (U i=0;i<2;++i) {
            auto& owner=i?blip.mSpatial->body:actor.mBody;
            owner.reset();
            detached[i].reset();
            auto body=std::make_unique<SPhysBody>(&physics,PhysBodyParameters{});
            body->mMass=c.mass;
            std::memcpy(&body->mOffset,c.offset,12);
            std::memcpy(&body->mPosition,c.position,12);
            std::memcpy(&body->mRotation,c.rotation,16);
            std::memcpy(&body->mVelocity,c.motion,12);
            std::memcpy(&body->mAngularMomentum,c.motion+3,12);
            bodies[i]=body.get();
            ((c.index+i)%7 ? owner:detached[i])=std::move(body);
        }
        for (auto& a:agents) a.mCorrection={};
    }
    void Step(const std::string& chunk) {
        aibrain64::Run(game.vm,chunk);
        for (auto* b:bodies) {
            gpg::Vector3 motion[]{b->mVelocity,b->mAngularMomentum};
            floats::Print(motion);
        }
        for (auto& a:agents) floats::Print(a.mCorrection);
    }
};
} // namespace entityforce
int main(int argc,char** argv) { return entityforce::Run<entityforce::Native>(argc,argv); }
