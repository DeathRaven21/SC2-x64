#include "creation_world.h"
#include "cmdadjacency_fixture.h"
#include "../src/moho/CommandAdjacency.h"

namespace cmdadjacency {
using namespace Moho;
struct Native : sitetest::Native {
    std::unique_ptr<RUnitBlueprint> local[nUnits];
    Native() {
        for (auto& b:local) b=std::make_unique<RUnitBlueprint>("structure",&rules);
    }
    bool staging=false;
    mutable U stageQueries=0;
    bool UseCommandGoal() const override { ++stageQueries;return staging; }
    ~Native() {
        for (auto& u:units) {
            u.mUnitMotion=nullptr;u.mArmy=nullptr;u.mTransport=nullptr;
            u.mUnit77C.Set(nullptr);u.mConstant.mBlueprint=nullptr;
        }
    }
    void Begin(const Board& b) {
        world.Begin(sim,target,b);
        world.terrain.map.SetPlayableArea({2,4,14,13});
        for (U i=0;i<nUnits;++i) {
            auto& a=b.units[i];
            auto& u=units[i];
            auto& model=*local[i];
            model.mFootprint={2,2,15,0,0,-50,50};
            model.mPhysics.mSkirtOffsetX=a.skirt[0];model.mPhysics.mSkirtOffsetZ=a.skirt[1];
            model.mPhysics.mSkirtSizeX=a.skirt[2];model.mPhysics.mSkirtSizeZ=a.skirt[3];
            u.mConstant.mBlueprint=&model;u.mConstant.mEntity=EntId{a.id};
            u.mVariable.mUnknown115=a.dead;u.mVariable.mUnknown114=a.building;
            u.mArmy=a.enemy?reinterpret_cast<SimArmy*>(this):nullptr;
            u.mVariable.mLayer=ELayer(a.layer);
            u.mUnitMotion=a.mobile?&motion:nullptr;
            world.Update(u,a.p);
            u.mSpatial->collision.reset();
            if (a.shape) u.mSpatial->collision=std::make_unique<DColPrimSphere>(gpg::Sphere{a.p,.875f},Vector3{});
        }
    }
    bool Adjacent(U a,U b) {
        return AdjacentSkirts(a<nUnits?units+a:nullptr,b<nUnits?units+b:nullptr);
    }
    void Collect() {
        auto result=AdjacentStructures(units[0]);
        Check(result.Link().Empty());
        Word(U(result.mMembers.size()));
        for (auto* e:result.mMembers) Word(U(e->AsUnit()-units));
    }
    bool InMap(U i,float margin,bool full) { return EntityWithinMap(units[i],margin,full); }
    U Platform(U flags) {
        units[0].mUnit77C.Set(flags&1?units+1:nullptr);
        units[1].mTransport=flags&2?this:nullptr;staging=flags&4;stageQueries=0;
        auto* platform=CurrentStagingPlatform(units[0]);
        Check(!platform || platform==units+1);
        return U(platform!=nullptr)+2*stageQueries;
    }
    void Vectors() {
        gpg::fastvector_n<Unit*,2> v;
        for (U n:{1,4,2,9,0,3}) {
            v.resize(n,units);v.ResetStorage();
            Check(v.empty() && v.capacity()==2 && v.mStart==v.mOriginal);
        }
    }
};
} // namespace cmdadjacency
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return cmdadjacency::Run<cmdadjacency::Native>(argc>1?std::atoi(argv[1]):4096);
}
