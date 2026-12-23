#include "animarchive_native.h"
#include "posearchive_fixture.h"
#include "../src/moho/AniPose.h"
#include "gpg/fastvector.h"

namespace animarchive {
using Fast=fastvector<CAniPoseBone>;
struct Native : NativeRegistry {
    RType* pose;
    Native() {
        ANIPOSE_RegisterReflection();
        SER_RunHelpers();
        pose=RTYPE_Of<CAniPose>();
        for (auto* t:{pose,RTYPE_Of<SAnimInterp>(),RTYPE_Of<SUserThreadAnim>(),RTYPE_Of<CAniPoseBone>()})
            Check(t->mSerSave && t->mSerLoad);
    }
    template<class V> static void Vector(V& v,U count) {
        auto* t=RTYPE_Of<V>();
        Check(t->mSize==sizeof(V) && t->mVersion==1 && t->mSerSave && t->mSerLoad);
        auto* idx=t->IsIndexed();
        Check(idx && !t->IsPointer());
        for (U size:{1u,3u,2u,7u,0u,count}) {
            idx->SetCount(&v,size);
            Check(idx->GetCount(&v)==int(size));
            for (U j=0;j<size;++j) {
                auto r=idx->SubscriptIndex(&v,j);
                Check(r.mObj==&v[j] && r.mType==RTYPE_Of<std::remove_reference_t<decltype(v[j])>>());
            }
        }
        CheckLexical(t->GetName(),t->GetLexical({&v,t}),&v,count);
    }
    void Save(FILE* f,U n) {
        std::vector<std::unique_ptr<CAniPose>> keep;
        fastvector_n<CAniPoseBone,2> extra;
        BinaryWriteArchive out(File(f));
        ResourceArchiveContext context(out,files);
        for (sequence=0;sequence<n;++sequence) {
            animtest::Generate(sequence);
            auto& p=*keep.emplace_back(std::make_unique<CAniPose>());
            if (Mesh()) p.mMesh=LoadMesh();
            p.mBoundingRadius=Time();
            p.mScale=Scale();
            Set(&p.mTransform,0);
            Vector(p.mBones,Bones());
            p.mBoneCount=int(VisibleCount());
            for (U i=0;i<Bones();++i) {
                auto& b=p.mBones[i];
                Set(&b.mLocal,2*i+1);
                Set(&b.mOffset,2*i+2);
                b.mFlags=Flags(i);
            }
            Vector(p.mControls,Controls());
            Vector(p.mUserControls,Controls()+1);
            Vector(p.mInterp,Controls());
            Vector(p.mUserAnims,Controls());
            std::shared_ptr<RScaResource> clip;
            if (Controls() && Clip()) clip=LoadClip();
            if (sequence==8) {
                AnimControl first(EAnimSampleMode::Clamp,clip,p.mMesh);
                Check(first.mId==0);
            }
            for (U i=0;i<Controls();++i) {
                auto& c=p.mControls[i];
                c=std::make_shared<AnimControl>();
                c->mAnimation=clip;
                c->mMesh=p.mMesh;
                c->mId=PoseId(i);
                c->mTime=Time()+i;
                c->mBoneMap={-1,0};
                p.mUserControls[Controls()-i]=c;
                p.mInterp[i].mControl=c;
                if (i%2==0) p.mUserAnims[i].mControl=c;
                SetMembers(p.mInterp[i],p.mUserAnims[i],i);
            }
            out.Write(pose,&p,nullptr);
            Vector<Fast>(extra,ExtraBones());
            for (U i=0;i<ExtraBones();++i) {
                auto& b=extra[i];
                Set(&b.mLocal,2*i);
                Set(&b.mOffset,2*i+1);
                b.mFlags=Flags(i);
            }
            out.Write(RTYPE_Of<Fast>(),static_cast<Fast*>(&extra),nullptr);
        }
    }
    void CheckOrder(CAniPose& p) {
        Check(p.mControls.size()==Controls() && Controls()<=3 && p.mBoneCount>0);
        auto clip=p.mControls[0]->mAnimation;
        for (U i=0;i<Controls();++i) {
            auto& saved=*p.mControls[i];
            saved.mBoneMap[0]=0;
            saved.mFade.Set(Weight(false));
            Check(saved.SetTime(float(i)*.5f));
        }
        VTransform early{};
        for (U id=EarlyId();id<=LateId();++id) {
            auto live=std::make_shared<AnimControl>(EAnimSampleMode::Clamp,clip,p.mMesh);
            Check(live->mId==int(id));
            if (id!=EarlyId() && id!=LateId()) continue;
            Check(!live->mBoneMap.empty());
            live->mBoneMap[0]=0;
            live->mFade.Set(Weight(true));
            Check(live->SetTime(1.5f) && p.AddControl(live));
            VTransform transform{};
            Check(p.Blend(0,p.mControls,transform));
            std::array<U,4> order{};
            for (U j=0;j<=Controls();++j) order[j]=U(p.mControls[j]->mId);
            TraceBlend(id,order,&transform);
            if (id==EarlyId()) early=transform;
            else Check(std::memcmp(&early,&transform,7*sizeof(float))!=0);
            Check(p.RemoveControl(live->mId));
        }
    }
    void Load(FILE* f,U n) {
        BinaryReadArchive in(File(f));
        ResourceArchiveContext context(in,manager);
        fastvector_n<CAniPoseBone,2> extra;
        for (sequence=0;sequence<n;++sequence) {
            animtest::Generate(sequence);
            CAniPose p;
            in.Read(pose,&p,nullptr);
            Check(p.mBoundingRadius==Time() && p.mScale==Scale() && p.mBoneCount==int(VisibleCount()));
            Check(p.mBones.size()==Bones() && bool(p.mMesh)==Mesh() && p.mSkeleton==p.Skeleton());
            Expect(&p.mTransform,0);
            for (U i=0;i<Bones();++i) {
                auto& b=p.mBones[i];
                Expect(&b.mLocal,2*i+1);
                Expect(&b.mOffset,2*i+2);
                Check(b.mFlags==(Flags(i)|1) && b.mPose==&p && b.mIndex==int(i) && b.Source());
                Check(b.mParent==p.Bone(b.Source()->parent));
            }
            for (int j=p.mBoneCount-1;j>=0;--j) animtest::Emit(&p.World(j),7);
            animtest::Step();
            Check(p.mControls.size()==Controls() && p.mUserControls.size()==Controls()+1);
            Check(p.mInterp.size()==Controls() && p.mUserAnims.size()==Controls() && !p.mUserControls.front());
            for (U i=0;i<Controls();++i) {
                auto& c=p.mControls[i];
                Check(c && c->mId==PoseId(i) && c->mTime==Time()+i);
                Check(c->mMesh==p.mMesh && bool(c->mAnimation)==Clip());
                Check(c->mAnimation==p.mControls.front()->mAnimation);
                Check(c->mBoneMap.size()==2 && c->mBoneMap[0]==-1 && c->mBoneMap[1]==0);
                Check(c==p.mUserControls[Controls()-i] && c==p.mInterp[i].mControl);
                Check(p.mUserAnims[i].mControl==(i%2 ? nullptr : c));
                CheckMembers(p.mInterp[i],p.mUserAnims[i],i);
            }
            if (OrderProbe()) CheckOrder(p);
            in.Read(RTYPE_Of<Fast>(),static_cast<Fast*>(&extra),nullptr);
            Check(extra.size()==ExtraBones());
            for (U i=0;i<ExtraBones();++i) {
                Expect(&extra[i].mLocal,2*i);
                Expect(&extra[i].mOffset,2*i+1);
                Check(extra[i].mFlags==(Flags(i)|1));
            }
            p.Rebind(-1);
            Check(!p.mBoneCount);
            p.Rebind(INT32_MAX);
            Check(p.mBoneCount==int(Bones()));
        }
    }
};
} // namespace animarchive
int main(int argc,char** argv) {
    return anires::Run<animarchive::Native>(argc>1 ? std::atoi(argv[1]) : 128,"posearchive64.tmp");
}
