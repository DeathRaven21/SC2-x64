#include "fxsample_fixture.h"
#include "../src/moho/RuntimeEffect.h"
#include "../src/moho/CollisionBeam.h"
#include "../src/moho/Projectile.h"
#include "../src/moho/Unit.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/BuildOccupancy.h"

namespace fxsample {
using namespace Moho;

struct Actor : Entity {
    U who=0;
    Pose local{};
    Pose LocalPose(int bone) const override {
        Bone(who,bone);
        return local;
    }
};

struct World {
    SpatialDB grid{32,32};
    STIMap terrain{32,32};
    gpg::BitArray2D mask{32,32};
    BuildOccupancy map{terrain,mask,mask,&grid};
    Sim sim;
    World() { sim.mOccupancy=&map; }
};

struct Native : World {
    CEffectManagerImpl manager{sim};
    CollisionBeam collision{sim};
    Projectile projectile;
    Unit unit;
    Actor a,b;
    CEfxBeam item{manager,nullptr,-1};

    void Evaluate(const Case& c) {
        a.local=c.local[0];
        b.local=c.local[1];
        b.who=1;
        Entity* sources[]{&a,&collision,&projectile,&unit,&a,nullptr};
        auto* src=sources[c.kind];
        if (src) {
            src->mUnknown1A1=c.kind==4;
            src->mVariable.mTransform28=c.a[0];
            src->mPendingCoords=c.a[1];
            src->mPendingScale=c.scale;
            if (!src->mSpatial) src->mSpatial=std::make_unique<EntitySpatialState>();
            auto& h=src->mSpatial->history;
            if (!h) h=std::make_unique<EntityPoseHistory>();
            h->index=c.index;
            for (unsigned i=0;i<25;++i) h->poses[i]=c.past[i];
        }
        b.mVariable.mTransform28=c.b[0];
        b.mPendingCoords=c.b[1];
        item.mAttached=c.attached;
        item.mSource.mParent.Set(src);
        item.mSource.mParentBone=c.bone;
        item.mTarget.mParent.Set(c.second ? &b:nullptr);
        item.mTarget.mParentBone=c.other;
        item.SetParameters(0,c.params,7);
        item.mRefresh=c.refresh;

        item.Place(c.local[0].position,c.dir);
        Print(item.mMatrix);
        Matrix m;
        bool valid=item.Sample(m,c.fraction,c.history);
        std::printf("s%d ",valid);
        Print(m);
        bool result=item.UpdateEndpoints();
        auto& p=item.mBeam;
        Output(result,!item.Empty(),item.mRefresh,p.separateEnd,p.start,p.end,p.rate,p.offset);
        item.Unlink();
    }
};
} // namespace fxsample

int main(int argc,char** argv) {
    return fxsample::Run<fxsample::Native>(argc,argv);
}
