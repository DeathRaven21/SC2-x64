#include "entitycommit_fixture.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/EntityIntel.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/Unit.h"

namespace entitycommit {
using namespace Moho;
static VTransform PoseOf(Pose p) { return {{p.w,p.x,p.y,p.z},p.position}; }
struct Native {
    struct Spec final : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    RUnitBlueprint bp{"commit",&spec};
    Sim sim;
    SpatialDB db{128,128};
    CIntel intel;
    Unit unit{&sim};
    Entity plain{&sim};
    Entity& e;
    EntitySpatialState& s;
    Native(const Input& v) : e(v.unit ? static_cast<Entity&>(unit) : plain),
                            s(*(e.mSpatial=std::make_unique<EntitySpatialState>())) {
        bp.mSizeX=v.size[0]; bp.mSizeY=v.size[1]; bp.mSizeZ=v.size[2];
        bp.mPhysics.mSkirtOffsetX=v.skirt[0]; bp.mPhysics.mSkirtOffsetZ=v.skirt[1];
        bp.mPhysics.mSkirtSizeX=v.skirt[2]; bp.mPhysics.mSkirtSizeZ=v.skirt[3];
        e.mConstant.mBlueprint=&bp;
        e.mVariable.mTransform28={{1,0,0,0},{}};
        e.mPendingCoords=PoseOf(v.pose[0]);
        sim.mTick=int(v.tick);
        s.entry=std::make_unique<SpatialEntry>(db,1,&e);
        if (v.history) {
            s.history=std::make_unique<EntityPoseHistory>();
            // The matching x86 fixture supplies a zeroed history buffer.
            for (auto& p:s.history->poses) p={};
            s.history->index=v.index;
        }
        if (v.shape==1) s.collision=std::make_unique<DColPrimSphere>(gpg::Sphere{{},2.25f},v.offset);
        if (v.shape==2) {
            draw::Box3f b{};
            std::memcpy(&b,&v.box,sizeof b);
            s.collision=std::make_unique<DColPrimBox>(b,v.offset);
        }
        if (v.intel) {
            s.intel=&intel;
            for (int i:{0,1,8}) {
                auto& h=intel.mSensors[i];
                h=std::make_unique<CIntelPosHandle>(nullptr,i==1 ? 12:320);
                if (i) h->Enable();
                h->mTick=int(v.tick);
            }
        }
    }
    void Pending(Pose p,float scale) { e.SetPending(PoseOf(p),scale); }
    void Set(Pose p) { e.SetPose(PoseOf(p)); }
    void Advance(U t) { sim.mTick=int(unsigned(sim.mTick)+t); }
    void Refresh() { e.RefreshBounds(); }
    void Apply() { e.ApplyPending(); }
    void Place() { e.PlaceIntel(); }
    void Unlink() { e.mDirty.Unlink(); }
    void Trace() {
        auto& data=e.mVariable;
        Raw(data.mTransform28); Raw(data.mTransform44); Raw(data.mUnknown60);
        Raw(e.mPendingCoords); Raw(e.mPendingScale);
        Raw(s.entry->Area()); Raw(s.bounds);
        Check(sim.mDirty.mPrev==&e.mDirty && sim.mDirty.mNext==&e.mDirty);
        Check(e.mDirty.mPrev==&sim.mDirty && e.mDirty.mNext==&sim.mDirty);
        if (s.collision) {
            if (auto* b=s.collision->GetBox()) Raw(*b);
            else Raw(*s.collision->GetSphere());
        }
        for (auto& h:intel.mSensors) if (h) { Raw(h->mCenter); Raw(h->mTick); }
    }
    void Past(int sample) {
        const auto& h=*s.history;
        Print(U(&h.Past(sample)-h.poses));
    }
    void HistoryState() {
        if (s.history) { Raw(s.history->poses); Raw(s.history->index); }
    }
};
} // namespace entitycommit
int main(int argc,char** argv) { return entitycommit::Run<entitycommit::Native>(argc,argv); }
