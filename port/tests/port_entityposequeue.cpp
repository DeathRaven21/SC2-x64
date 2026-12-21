#include "entityposequeue_fixture.h"
#include "../src/moho/TextureScroller.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/AniPose.h"

namespace posequeue {
using namespace Moho;
struct Native {
    Sim sim;
    Entity actor{&sim};
    std::shared_ptr<CAniPose> poses[3];
    Native() {
        for (auto& p:poses) p=std::make_shared<CAniPose>();
    }
    void Add(const Record& r) {
        SScroller s;
        std::memcpy(&s,&r,41);
        SetTextureScroller(actor,s);
        Check(actor.mPreTick && actor.mPreTick==actor.mSpatial->scroller.get());
    }
    void Remove(U index) {
        RemoveTextureScroller(actor,index);
        if (!actor.mPreTick) Check(!actor.mSpatial && !actor.mVariable.mUVManipulators.size());
    }
    void Tick(U tick) {
        sim.mTick=int(tick);
        const auto result=actor.Execute();
        Check(actor.mLastTick==int(tick));
        auto& scroller=*actor.mSpatial->scroller;
        Check(scroller.mEntity==&actor);
        std::printf("%d %u\n",result,U(scroller.mScrollers.size()));
        auto& v=actor.mVariable.mUVManipulators;
        Trace(v.begin(),U(v.size()*28));
    }
    void Pose(U id,U index) {
        actor.mSpatial->pose=poses[index];
        sim.QueueEntityPose({id},actor.mSpatial->pose);
        actor.mSpatial->pose.reset();
        auto& p=sim.mEntityPoses.back();
        Check(p.first.value==id && p.second==poses[index]);
        std::printf("%u %u %u\n",id,U(sim.mEntityPoses.size()),U(poses[index].use_count()));
    }
};
} // namespace posequeue
int main(int argc,char** argv) {
    return posequeue::Cases<posequeue::Native>(argc>1 ? std::atoi(argv[1]) : 512);
}
