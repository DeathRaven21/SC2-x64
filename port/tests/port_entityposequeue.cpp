#include "entityposequeue_fixture.h"
#include "../src/moho/TextureScroller.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/EntityFrameVector.h"
#include "../src/moho/AniPose.h"

namespace posequeue {
using namespace Moho;
struct Native {
    Sim sim;
    Entity actor{&sim};
    std::shared_ptr<CAniPose> poses[3];
    Native() {
        for (auto& p:poses) p=std::make_shared<CAniPose>();
        Insertions();
    }
    void Insertions() {
        std::vector<QueuedEntityPose> queue;
        for (U n=0;n<47;++n) {
            U i=(n*7)%3,pos=(n%4==0) ? n:(n*5)%(n+1);
            {
                QueuedEntityPose item{EntId{n+1},n%5 ? poses[i]:nullptr};
                auto& src=n%7==1 ? queue[n/2]:item;
                auto it=InsertFrameRecords(queue,pos,1,src);
                Check(it==queue.begin()+pos && queue.size()==n+1);
            }
            std::printf("%u",U(queue.capacity()));
            for (auto& p:poses) std::printf(".%u",U(p.use_count()));
            for (auto& entry:queue) std::printf(" %u",entry.first.value);
            std::puts("");
        }
        queue.clear();
        for (auto& p:poses) Check(p.use_count()==1);
        try {
            InsertFrameRecords(queue,0,0x15555556,QueuedEntityPose{});
            Check(false);
        } catch (const std::length_error& e) {
            Check(!std::strcmp(e.what(),"vector<T> too long"));
        }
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
        std::printf("%u %u %u %u\n",id,U(sim.mEntityPoses.size()),U(poses[index].use_count()),
                    U(sim.mEntityPoses.capacity()));
    }
};
} // namespace posequeue
int main(int argc,char** argv) {
    return posequeue::Cases<posequeue::Native>(argc>1 ? std::atoi(argv[1]) : 512);
}
