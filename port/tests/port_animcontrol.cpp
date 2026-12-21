#include "animcontrol_fixture.h"
#include "../src/moho/AnimControl.h"
#include "../src/moho/ScaResource.h"
#include "../src/moho/ScmResource.h"

namespace animtest {
using namespace Moho;
struct Native {
    static void Setup() {
        AnimControl empty;
        VTransform v;
        Check(!empty.SetTime(2) && !empty.Sample(0,v));
    }
    static void Finish() { AnimControl::ClearBoneCache(); }
    std::shared_ptr<RScmResource> mesh;
    std::shared_ptr<RScaResource> clip;
    std::unique_ptr<AnimControl> anim;
    std::vector<int> saved;
    Native(const std::string& path,const std::string& source,U mode) {
        mesh=RScmResource::Create(source.c_str(),gpg::CopyMemBuffer(scmtest::file.data(),U(scmtest::file.size())));
        clip=std::make_shared<RScaResource>();
        Check(mesh && clip->Load(path.c_str(),gpg::CopyMemBuffer(file.data(),U(file.size()))));
        anim=std::make_unique<AnimControl>(EAnimSampleMode(mode),clip,mesh);
        Check(anim->Animation()==clip && mesh.use_count()==2);
        AnimControl hit(EAnimSampleMode(mode),clip,mesh);
        Check(hit.mId==anim->mId+1 && hit.mBoneMap==anim->mBoneMap);
    }
    ~Native() {
        if (!saved.empty()) saved.swap(anim->mBoneMap);
        anim.reset();
        Check(mesh.use_count()==1 && clip.use_count()==1);
    }
    void Invalid() {
        Check(!clip->HasValidTracks());
        IdentityMap(clip->Header().bones);
        Check(anim->SetTime(anim->Duration()*.25f));
        VTransform v{};
        for (unsigned i=0;i<clip->Header().bones;++i) Check(!anim->Sample(i,v));
    }
    void Header(U n) {
        Check(anim->mBoneMap.size()==n);
        Emit(U(anim->mId));
        Emit(U(anim->mMode));
        Emit(floats::Bits(anim->Duration()));
        Emit(anim->mBoneMap.data(),n);
        Step();
        if (binary) return;
        auto& f=anim->mFade;
        f.Set(1);
        f.FadeTo(0,.6f);
        f.Update(.075f);
        f.FadeTo(.5f,.25f);
        Emit(&f,7);
        f.Set(trial%3 ? .25f : 1.f);
        Emit(&f,7);
        for (float duration:{.001f,.5f,-.4f,.75f,.0001f,0.f}) {
            f.FadeTo(duration>.5f ? .75f : 0.f,duration);
            Emit(&f,7);
            for (float dt:{.1f,.05f,.2f,.35f,.35f,.0f}) {
                f.Update(dt);
                Emit(&f,7);
            }
            Step();
        }
    }
    void IdentityMap(U n) {
        saved.swap(anim->mBoneMap);
        for (U i=0;i<n;++i) anim->mBoneMap.push_back(int(i));
    }
    void Time(float t) {
        Check(anim->SetTime(t));
        Emit(floats::Bits(anim->mSampleTime));
        Emit(floats::Bits(anim->mTime));
        Emit(floats::Bits(anim->mPreviousTime));
        auto& context=anim->mSample;
        Check(context.mValid);
        Emit(&context,2);
        Emit(context.mFirstFrame);
        Emit(context.mSecondFrame);
    }
    void Sample(U i) {
        VTransform a{},b{};
        bool ok=anim->Sample(i,a);
        anim->ClearSample();
        Check(!anim->mSample.mValid && anim->mSample.mFraction==-1);
        Check(anim->Sample(i,b)==ok && !anim->mSample.mValid);
        Check(!std::memcmp(&a,&b,sizeof a));
        Check(anim->PrepareSample());
        Emit(ok);
        if (ok) Emit(&a,7);
    }
};
} // namespace animtest
int main(int argc,char** argv) {
    return animtest::Run<animtest::Native>(argc,argv);
}
