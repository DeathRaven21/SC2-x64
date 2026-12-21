#include "anipose_fixture.h"
#include "../src/moho/AniPose.h"
#include "../src/moho/AnimControl.h"
#include "../src/moho/ScmResource.h"
#include "gpg/RType.h"
#include <cstring>

namespace posetest {
using namespace Moho;
using namespace gpg;
static VTransform Convert(const Transform& t) {
    VTransform result;
    std::memcpy(&result,t.data,sizeof result);
    return result;
}
template<class T> void Type(U mask) {
    auto* type=RTYPE_Of<T>();
    Check(type && type->mSize==sizeof(T));
    if (!binary) std::printf("%s %u\n",type->GetName(),type->mVersion);
    for (U i=0;i<6;++i) Check(bool(type->mFuncs[i])==bool(mask&(1<<i)));
    if (!mask) return;
    alignas(T) char place[sizeof(T)]{};
    RRef obj=type->NewRef(),out;
    Check(obj.mObj && obj.mType==type);
    auto construct=reinterpret_cast<RRef* (*)(RRef*,void*)>(type->mFuncs[3]);
    auto destroy=reinterpret_cast<void (*)(void*)>(type->mFuncs[5]);
    Check(construct(&out,place)==&out && out.mObj==place && out.mType==type);
    destroy(place);
    obj.Delete();
}

struct Native {
    static void Setup() {
        ANIPOSE_RegisterTypes();
        Type<SAnimInterp>(45);
        Type<SUserThreadAnim>(45);
        Type<CAniPose>(63);
        Type<CAniPoseBone>(0);
        CAniPose p;
        Check(!p.mSkeleton && !p.mBoneCount && p.mBoundingRadius==0 && p.mScale==1 && !p.Skeleton());
        CAniPoseBone b;
        Check(b.mFlags==11 && !b.Source() && b.BindTransform().rotation.w==1);
    }
    static void Finish() {}
    std::shared_ptr<RScmResource> mesh;
    CAniPose pose;
    Native(const std::string& path,float scale)
        : mesh(RScmResource::Create(path.c_str(),CopyMemBuffer(file.data(),U(file.size())))),
          pose(scale,mesh) {
        Check(mesh && pose.Skeleton()==mesh->Skeleton().get() && mesh.use_count()==2);
    }
    void Controls() {
        const int ids[]={12,-1,12,7,22,9};
        int i=0;
        for (int id:ids) {
            auto item=std::make_shared<AnimControl>();
            item->mId=id;
            item->mTime=float(++i);
            item->mUsePreviousTime=true;
            item->mSample.mValid=true;
            item->mBoneMap={-1,i};
            item->mUnknown40={2};
            Check(pose.AddControl(item));
            pose.mUserAnims.push_back({float(id),.5f,2.f,item,id});
        }
        std::shared_ptr<AnimControl> found;
        Check(pose.FindControl(12,found) && found->mTime==1);
        Check(!pose.FindControl(123,found) && found->mTime==1);
        (void)pose.World(0);
        Check(pose.RemoveControl(12) && !(pose.Bone(0)->mFlags&1));
        Check(!pose.RemoveControl(-2) && (pose.Bone(0)->mFlags&1));
        Check(pose.FindControl(12,found) && found->mTime==3);
        for (auto& c:pose.mControls) Emit(U(c->mId));
        EmitStep();
        CAniPose other(pose);
        for (bool reset:{false,true}) {
            other.Copy(pose,reset);
            Check(other.mControls.size()==5 && other.mUserAnims.size()==6);
            for (U j=0;j<5;++j) {
                auto& a=*other.mControls[j];
                auto& b=*pose.mControls[j];
                Check(&a!=&b && a.mTime==b.mTime && a.mId==b.mId && a.mUsePreviousTime!=reset);
                Check(!a.mSample.mValid && a.mBoneMap==b.mBoneMap && a.mUnknown40.empty());
            }
            for (U j=0;j<6;++j) Check(other.mUserAnims[j].mControl==pose.mUserAnims[j].mControl);
        }
    }
    static void Dump(CAniPose& p,U n) {
        Check(p.mBoneCount==int(n) && p.SourceCount()==int(n));
        Check(!p.Bone(-1) && !p.Bone(n) && !p.IsVisible(-1) && !p.IsVisible(n));
        Check(!p.BoneName(-1) && !p.BoneName(n) && !p.SourceBone(n));
        Check(&p.World(-1)==&p.mTransform && &p.World(n)==&p.mTransform);
        Emit(&p.mTransform,7);
        Emit(floats::Bits(p.mScale));
        Emit(floats::Bits(p.mBoundingRadius));
        for (int i=int(n)-1;i>=0;--i) {
            auto& b=*p.Bone(i);
            auto* source=b.Source();
            Check(b.mPose==&p && b.mIndex==i && source==p.SourceBone(i));
            Check(b.mParent==p.Bone(source->parent) && source->name==p.BoneName(i));
            Check(&b==static_cast<const CAniPose&>(p).Bone(i));
            Emit(b.mFlags);
            Emit(p.IsVisible(i));
            Emit(&b.mLocal,7);
            Emit(&b.mOffset,7);
            auto bind=b.BindTransform();
            Emit(&bind,7);
        }
        for (int i=int(n)-1;i>=0;--i) {
            auto& world=p.World(i);
            Check(&world==&p.Bone(i)->World());
            Emit(&world,7);
            Emit(p.Bone(i)->mFlags);
        }
        EmitStep();
    }
    void Snapshot(U n) { Dump(pose,n); }
    void Set(const Transform& t) { pose.SetTransform(Convert(t)); }
    void Rotate(int i,const Transform& t) { pose.Bone(i)->Rotate(Convert(t).rotation); }
    void Translate(int i,const Transform& t) { pose.Bone(i)->Translate(Convert(t).position); }
    void TransformBy(int i,const Transform& t) { pose.Bone(i)->Transform(Convert(t)); }
    void SetLocal(int i,const Transform& t) { pose.Bone(i)->SetTransform(Convert(t)); }
    void Absolute(int i) { pose.Bone(i)->SetAbsolute(); }
    void Visible(int i,bool val,bool recursive) { pose.SetVisible(i,val,recursive); }
    void Mark(int i) { pose.MarkAnimated(i); }
    void Reset() { pose.ResetBones(); }
    void Copy(U mode) {
        CAniPose other;
        if (!mode) {
            CAniPose copy(pose);
            Dump(copy,pose.mBoneCount);
            other=copy;
        } else if (mode==1) {
            auto type=RTYPE_Of<CAniPose>();
            RRef src=REF_MakeDynamic(&pose),out;
            auto clone=reinterpret_cast<RRef* (*)(RRef*,RRef*)>(type->mFuncs[1]);
            auto place=reinterpret_cast<RRef* (*)(RRef*,void*,RRef*)>(type->mFuncs[4]);
            alignas(CAniPose) char data[sizeof(CAniPose)]{};
            Check(clone(&out,&src)==&out && out.mType==type && out.mObj);
            Dump(*static_cast<CAniPose*>(out.mObj),pose.mBoneCount);
            out.Delete();
            Check(place(&out,data,&src)==&out && out.mType==type && out.mObj==data);
            auto* p=static_cast<CAniPose*>(out.mObj);
            Dump(*p,pose.mBoneCount);
            p->~CAniPose();
            other.Copy(pose,true);
        } else if (mode==2) {
            other.Copy(pose,true);
            other.CopyTransforms(pose);
        } else other.Copy(pose);
        Dump(other,pose.mBoneCount);
    }
};
} // namespace posetest

int main(int argc,char** argv) {
    return posetest::Run<posetest::Native>(argc,argv);
}
