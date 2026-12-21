#include "ai_occupancy.h"
#include "pathoccupancy_fixture.h"
#include "../src/moho/AiPathOccupancy.h"
#include "../src/moho/UnitLifecycle.h"
#include "../src/moho/SimArmy.h"

namespace pathoccupancy {
using namespace Moho;
struct Spec : ISpec {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native {
    buildcheck::World world;
    Spec spec;
    Sim sim;
    Army army[2];
    IFormationInstance formation;
    CUnitMotion motion;
    RUnitBlueprint bp[2]{{"first",&spec},{"second",&spec}};
    Unit units[2];
    Native() {
        sim.mOccupancy=&world.view;
        for (int i=0;i<2;++i) {
            units[i].mSim=&sim;
            world.Add(units[i],bp[i]);
        }
    }
    ~Native() {
        for (auto& u:units) {
            u.mUnitMotion=nullptr;u.mTransport=nullptr;
            u.mGuardTarget.Set(nullptr);u.mArmy=nullptr;
        }
    }
    void Run(const Sample& s) {
        for (int i=0;i<2;++i) {
            auto& a=s.a[i];auto& u=units[i];
            bp[i].mFootprint={a.x,a.z,15,a.flags,0,-50,50};
            bp[i].mAir.mCanFly=a.air;
            bp[i].mSizeX=a.x*.75f;
            u.mConstant.mEntity=EntId{a.id};
            u.mVariable.mLayer=ELayer(a.layer);
            u.mVariable.mUnknown115=a.dead;u.mUnknown1A1=a.destroyed;
            u.mUnitVariable.mUnknown20=a.state;
            u.mGuardTarget.Set(a.guard ? &units[1-i]:nullptr);
            u.mRelatedUnit.Set(a.related ? &units[1-i]:nullptr);
            u.mBuildTarget.Set(a.build ? units:nullptr);
            u.mUnit890.Set(a.leader ? units+a.leader-1:nullptr);
            u.mUnitMotion=a.mobile ? &motion:nullptr;
            u.mTransport=a.transport ? reinterpret_cast<IAiTransport*>(&motion):nullptr;
            u.mUnknown9AF=a.attached;
            u.mArmy=&army[s.enemy ? i:0];
            auto& life=u.EnsureLifecycle();
            life.mNaval=a.naval;
            auto& cache=life.mInfoCache;
            cache.mFormation=s.same ? &formation:nullptr;
            cache.mUnknown898=a.rank;cache.mUnknown8A4=a.score;
            world.Update(u,a.p);
            u.mVariable.mTransform44.position=a.moving ? Vector3{}:a.p;
            std::memcpy(&u.mVariable.mTransform28.rotation,a.q,16);
        }
        auto& a=units[0];auto& b=units[1];
        auto& shape=b.mSpatial->collision;
        shape.reset();
        draw::Box3f box{};
        std::memcpy(&box,&s.box,sizeof box);
        if (s.shape==1) shape=std::make_unique<DColPrimBox>(box,Vector3{});
        if (s.shape==2) shape=std::make_unique<DColPrimSphere>(gpg::Sphere{box.center,box.extent.x},Vector3{});
        if (shape) b.mSpatial->bounds=shape->Bounds();
        auto* leader=FacingPriority(a,b);
        Print(U(leader==&a ? 1:leader==&b ? 2:0));
        Print(U(PathUnitSize(b)));
        Print(U(IgnoreFormationMate(a,b)));Print(U(IgnoreFormationMate(b,a)));
        Print(U(UnitHasPathPriority(a,b)));
        Print(U(UnitHasPathPriority(b,a)));
        SpatialHit hit{13,nullptr,7};
        box.center=s.target;
        Print(U(IntersectPathBox(b,box,hit)));Print(hit.type);Print(U(hit.entity==&b));Print(hit.value);
        for (int mode=0;mode<3;++mode) {
            Print(U(IgnorePathUnit(a,&b,mode)));
            Print(U(PathUnitBlocked(world.view,{7,7},a,mode)));
            auto p=a.GetPosition();
            Print(U(PathUnitBlocked(world.view,a,p,p,mode)));
            Print(U(PathUnitBlocked(world.view,a,p,s.target,mode)));
            Print(U(PathUnitBlocked(world.view,a,s.target,p,mode)));
            SOCellPos first{7,7},last{10,7};
            Print(U(PathUnitBlocked(world.view,a,first,first,mode)));
            Print(U(PathUnitBlocked(world.view,a,first,last,mode)));
        }
        Print(U(PathUnitBlocked(a,s.target)));
    }
};
} // namespace pathoccupancy
int main(int argc,char** argv) { return pathoccupancy::Run<pathoccupancy::Native>(argc,argv); }