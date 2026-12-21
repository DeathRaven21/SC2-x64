#include "entitypulse_fixture.h"
#include "../src/moho/Entity.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/TextureScroller.h"

namespace pulse {
using namespace Moho;

static VTransform Transform(const Pose& data) {
    VTransform p;
    std::memcpy(&p,&data,sizeof p);
    return p;
}
struct Actor : Entity {
    using Entity::Entity;
    VTransform local{},world{};
    VTransform WorldPose(int index) const override { Event('w',index);return world; }
    VTransform LocalPose(int index) const override { Event('l',index);return local; }
};
struct Motor final : EntityMotion {
    U id;
    Entity& owner;
    Motor(U n,Entity& e) : id(n),owner(e) {}
    void Attach(Entity& e) override {
        Check(&owner==&e && e.mMotion.get()==this);
        Event('a',id);
    }
    void Tick(Entity& e) override { Check(&owner==&e);Event('t',id); }
    ~Motor() override { Event('d',id); }
};
struct Native {
    Sim sim;
    CTaskStage stage;
    CTaskThread thread{&stage};
    Actor parent{&sim},actor{&sim};
    CTextureScroller controller{&actor};
    explicit Native(const Case& d) {
        if (d.thread) CTask::Attach(&actor,&thread,false);
        parent.world=Transform(d.parent);
        actor.local=Transform(d.local);
        actor.mAttachOffset=Transform(d.offset);
        SScroller item;
        item.mType=SCROLLTYPE_PingPong;
        item.mTicks=200;
        controller.mScrollers.push_back(item);
    }
    void Execute(const Step& s) {
        sim.mTick=s.tick;
        parent.mLastTick=s.sameTick ? actor.mLastTick:actor.mLastTick+1;
        actor.mParent.Set(s.parent ? &parent:nullptr);
        actor.mParentBone=s.first;
        actor.mBone=s.second;
        actor.mPreTick=s.scroller ? &controller:nullptr;
        thread.mPending=13;
        if (s.waiting) thread.StartWaiting();
        else thread.StopWaiting();
        if (s.install) actor.SetMotion(std::make_unique<Motor>(s.tick,actor));
        int result=actor.Execute();
        Pose output;
        std::memcpy(&output,&actor.mPendingCoords,sizeof output);
        auto* root=thread.mWaiting ? &stage.mWaiting:&stage.mRunning;
        Check(thread.mNext==root && root->mPrev==&thread);
        State(result,actor.mLastTick,controller.mScrollers.front().mTicks,thread.mPending,
              thread.mWaiting,!actor.mDirty.Empty(),output,actor.mPendingScale);
    }
    void Lights(const Case& c) {
        for (U i=0;i<c.id%11;++i) {
            DynamicLight light;
            static_assert(sizeof(light)==sizeof(Lamp));
            std::memcpy(&light,c.lights+i,sizeof light);
            actor.AddLight(light);
            AppendDynamicLight(sim.mNewLights,light);
        }
        if (c.id%11) {
            Check(actor.mSpatial->lights.size()==c.id%11);
            Check(sim.mNewLights.size()==actor.mSpatial->lights.size());
            Check(!std::memcmp(sim.mNewLights.data(),actor.mSpatial->lights.data(),
                               sim.mNewLights.size()*sizeof(DynamicLight)));
            for (const auto& light:actor.mSpatial->lights) Print(light);
        }
    }
};
} // namespace pulse
int main(int argc,char** argv) { return pulse::Run<pulse::Native>(argc,argv); }
