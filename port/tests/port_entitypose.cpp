#include "entitypose_fixture.h"
#include "../src/moho/AniPose.h"
#include "../src/moho/ScmResource.h"
#include "../src/moho/Unit.h"
#include "../src/moho/CUnitCommand.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/UnitBlueprint.h"

namespace entitypose {
using namespace Moho;
using namespace gpg;
static VTransform PoseOf(const Transform& t) {
    VTransform p;
    std::memcpy(&p,t.data,sizeof p);
    return p;
}
struct Native {
    struct Spec : ISpec {
        int next=0;
        int NextBlueprintOrdinal() override { return next++; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    RUnitBlueprint bp{"pose",&spec};
    std::shared_ptr<RScmResource> mesh;
    CAniPose pose;
    Sim sim;
    STIMap map{4,4};
    Entity child;
    Unit parent;
    static void Setup() {}
    static void Finish() {}
    Native(const std::string& path,const Sample& s)
        : mesh(RScmResource::Create(path.c_str(),CopyMemBuffer(file.data(),unsigned(file.size())))),
          pose(s.scale[0],mesh) {
        Check(bool(mesh));
        bp.mSizeY=s.height;
        bp.mCollisionOffsetX=s.center[0];
        bp.mCollisionOffsetY=s.center[1];
        bp.mCollisionOffsetZ=s.center[2];
        pose.SetTransform(PoseOf(s.world));
        parent.mActor=std::make_unique<CAniActor>(
            CAniActor::Pose(CAniActor::Pose{},&pose),CAniActor::Pose{});
        for (auto* e:{&child,static_cast<Entity*>(&parent)}) {
            e->mConstant.mBlueprint=&bp;
            e->mVariable.mScmResource=mesh;
            e->mVariable.mUnknown0C={s.scale[0],s.scale[1],s.scale[2]};
            e->mVariable.mTransform28=PoseOf(s.world);
            e->mPendingCoords=PoseOf(s.offset);
            e->mAttachOffset=PoseOf(s.offset);
        }
        child.mParent.Set(&parent);
        for (auto& bone:mesh->Skeleton()->Bones()) bp.mAI.mTargetBones.push_back(bone.name);
    }
    void Water(U seed,float surface,bool enabled,bool known,bool empty) {
        auto& bones=bp.mAI.mTargetBones;
        decltype(bp.mAI.mTargetBones) saved;
        if (empty) saved.swap(bones);
        CRandomStream rng(seed);
        sim.mRandom=&rng;
        sim.mMap=&map;
        map.SetWater(enabled,surface);
        parent.mSim=&sim;
        ReconBlip blip(&sim);
        blip.mVariable.mTransform28=parent.mVariable.mTransform28;
        if (known) blip.mSource.Set(&parent);
        SCommandTarget target;
        for (auto side:{TargetWaterSide::Above,TargetWaterSide::Below}) {
            int bone=42;
            Emit(parent.SelectTargetBone(bone,side));
            Emit(U(bone));
            bone=42;
            Emit(blip.SelectTargetBone(bone,side));
            Emit(U(bone));
            Entity* refs[]={&parent,&blip,&child,nullptr};
            for (auto* e:refs) {
                target.mEntity.Set(e);
                target.mBone=42;
                target.SelectTargetBone(side);
                Emit(U(target.mBone));
            }
            Emit(rng.mTwister.Next());
        }
        if (empty) saved.swap(bones);
        sim.mRandom=nullptr;
        parent.mSim=nullptr;
    }
    void Limit(int n) { pose.mBoneCount=n; }
    void Query(int bone,int count) {
        child.mBone=bone;
        child.mParentBone=bone<0 ? bone : count-1-bone;
        auto write=[](VTransform v) { Emit(&v,7); };
        write(child.LocalPose(bone));
        write(child.WorldPose(bone));
        write(parent.LocalPose(bone));
        write(parent.WorldPose(bone));
        write(child.AttachedTransform());
        if (bone>=0 && bone<count) {
            Emit(U(child.FindBone(bp.mAI.mTargetBones[bone].c_str())));
            auto pos=parent.TargetPosition(bone);
            Emit(&pos,3);
        }
    }
};
} // namespace entitypose
int main(int argc,char** argv) {
    using Driver=entitypose::Native;
    return posetest::RunMeshes<Driver>(argc,argv,entitypose::Compare<Driver>);
}
