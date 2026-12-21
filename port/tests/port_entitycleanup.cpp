#include "entitycleanup_fixture.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Entity.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/EntityIntel.h"
#include "../src/moho/PhysBody.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/TextureScroller.h"
#include <new>

// Observe only the component allocations selected by the fixture.
void* operator new(std::size_t size) {
    if (auto* p=std::malloc(size?size:1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { teardown::Free(p); }
void operator delete(void* p,std::size_t) noexcept { teardown::Free(p); }

namespace teardown {
using namespace Moho;
static void Release(char id) {
    Check(Entity::InstanceCount()==1);
    Event(id);
}
struct Motor final : EntityMotion {
    Entity& e;
    Case c;
    Motor(Entity& e,Case c) : e(e),c(c) {}
    void Attach(Entity&) override {}
    void Tick(Entity&) override {}
    ~Motor() override {
        auto& s=*e.mSpatial;
        Check(!e.mSim->mEntities->Find(e.mConstant.mEntity));
        Check(!e.mDirty.Empty() && s.lods.empty() && !s.pose.use_count());
        Check(bool(s.body)==bool(c.mask&Physics) && bool(s.restoredIntel)==bool(c.mask&Intel));
        Check((!s.lights.empty())==bool((c.mask&Lights) && c.records));
        Release('M');
    }
};
struct Sensor final : CIntelPosHandle {
    U index;
    explicit Sensor(U i) : index(i) {}
    ~Sensor() override { Release(char('0'+index)); }
};
struct Exit {};
struct Native {
    SpatialDB grid{32,32};
    STIMap terrain{32,32};
    gpg::BitArray2D cells{32,32};
    BuildOccupancy map{terrain,cells,cells,&grid};
    Sim sim;
    EntityDB db;
    Native() {
        // Failure before a spatial entry is installed must restore the count.
        try {
            Entity invalid(sim,0u);
            Check(false);
        } catch (const std::logic_error&) { Check(Entity::InstanceCount()==0); }
        sim.mOccupancy=&map;
        sim.mEntities=&db;
    }
    void Test(Case c) {
        {
            std::vector<SScroller> scratch(c.temp);
            if (c.temp) Watch('T',scratch.data());
        }
        auto id=db.Allocate(0);
        try {
            Entity e(sim,id,0x800);
            auto& s=*e.mSpatial;
            if (c.mask&History) {
                s.history=std::make_unique<EntityPoseHistory>();
                Watch('H',s.history.get());
            }
            if (c.mask&Collision) {
                s.collision=std::make_unique<DColPrimSphere>(gpg::Sphere{},gpg::Vector3{});
                Watch('C',s.collision.get());
            }
            if (c.mask&Intel) {
                s.restoredIntel=std::make_unique<CIntel>();
                s.intel=s.restoredIntel.get();
                Watch('I',s.intel);
                for (U i=0;i<9;++i) if (c.sensors&(1u<<i))
                    s.intel->mSensors[i]=std::make_unique<Sensor>(i);
            }
            if (c.mask&Scroller) {
                s.scroller=std::make_unique<CTextureScroller>(&e);
                e.mPreTick=s.scroller.get();
                Watch('S',s.scroller.get());
                s.scroller->mScrollers.resize(c.records);
                if (c.records) Watch('s',s.scroller->mScrollers.data());
            }
            if (c.mask&Physics) {
                s.body=std::make_unique<SPhysBody>(nullptr,PhysBodyParameters{});
                Watch('P',s.body.get());
            }
            if (c.mask&Motion) e.mMotion=std::make_unique<Motor>(e,c);
            if ((c.mask&Models) && c.records) {
                s.lods.assign(c.records,std::shared_ptr<RScmResource>(nullptr,[](auto) { Release('L'); }));
                Watch('l',s.lods.data());
            }
            if ((c.mask&Lights) && c.records) {
                s.lights.resize(c.records);
                Watch('D',s.lights.data());
            }
            if (c.mask&Pose) s.pose=std::shared_ptr<CAniPose>(nullptr,[](auto) { Release('A'); });
            if (c.mask&Mesh)
                e.mVariable.mScmResource=std::shared_ptr<RScmResource>(nullptr,[](auto) { Release('V'); });
            if (c.mask&Name) {
                e.mStatsName=longName;
                Watch('N',e.mStatsName.data());
            }
            Check(Entity::InstanceCount()==1);
            if (c.unwind) throw Exit{};
        } catch (const Exit&) { Check(c.unwind); }
        Check(!Entity::InstanceCount() && sim.mDirty.Empty() && !db.Find(id));
        sim.mStage958.Tick();
        db.Update();
    }
};
} // namespace teardown
int main(int argc,char** argv) {
    return teardown::Run<teardown::Native>(argc,argv);
}
