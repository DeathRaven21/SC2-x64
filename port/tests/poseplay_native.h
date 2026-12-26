#pragma once
#include "poseplay_fixture.h"
#include "../src/moho/AniPose.h"
#include "../src/moho/AnimControl.h"
#include "../src/moho/ScaResource.h"
#include "../src/moho/ScmResource.h"
#include "../src/moho/STIEntityInfo.h"

namespace poseplay {
using namespace Moho;
struct Native {
    static void Setup() {
        Check(!SUserThreadAnim{}.mControl && !SAnimInterp{}.mControl);
    }
    static void Finish() { AnimControl::ClearBoneCache(); }
    std::shared_ptr<RScmResource> mesh;
    std::shared_ptr<RScaResource> clip;
    CAniPose a,b,out;
    Native(const std::string& path,const std::string& model,float scale)
        : mesh(RScmResource::Create(model.c_str(),gpg::CopyMemBuffer(scmtest::file.data(),U(scmtest::file.size())))),
          clip(std::make_shared<RScaResource>()),a(scale,mesh),b(a),out(a) {
        Check(mesh && clip->Load(path.c_str(),gpg::CopyMemBuffer(file.data(),U(file.size()))));
        int count=out.mBoneCount;
        Check(count>0);
        out.World(0);
        out.mBoneCount=0;
        out.Invalidate();
        Check(out.mBones[0].mFlags&CAniPoseBone::Dirty);
        out.mBoneCount=count;
    }
    void Add(U side,Source source) { Add(side,source,clip); }
    void Add(U side,Source source,const std::shared_ptr<RScaResource>& animation) {
        auto control=std::make_shared<AnimControl>(EAnimSampleMode(source.mode),animation,mesh);
        control->mId=source.id;
        control->mRate=source.rate;
        control->SetTime(source.previous);
        control->SetTime(source.time);
        control->mUsePreviousTime=source.usePrevious;
        control->mFade.Set(source.weight);
        Check((side ? b : a).AddControl(control));
        auto alias=control;
        Check(alias.use_count()==3);
    }
    void Merge() {
        out.BuildInterpolation(a,b);
        for (auto* p:{&a,&b})
            for (auto& c:p->mControls) Emit(c->mUsePreviousTime);
        Check(out.mControls.size()==out.mInterp.size());
        for (U i=0;i<out.mInterp.size();++i) {
            auto& v=out.mInterp[i];
            Check(v.mControl==out.mControls[i] && v.mControl->mId==v.mId);
            Emit(v.mTime,2);
            Emit(v.mWeight,2);
            Emit(U(v.mId));
        }
        Step();
    }
    float Interpolate(float fraction) { return out.UpdateInterpolation(fraction); }
    void Fade(float dt) {
        for (auto& c:out.mControls)
            if (dt==.2f && c->mId%2) c->mFade.FadeTo(0,.25f);
        out.UpdateFades(dt);
    }
    void Users(const std::vector<User>& users) {
        std::vector<SSTIUserThreadAnimationInfo> input;
        for (const auto& u:users) input.push_back({clip,u.id,u.startTick,u.rate,u.loop});
        out.SyncUserAnimations(input);
        Check(out.mUserAnims.size()==out.mUserControls.size());
        for (U i=0;i<out.mUserAnims.size();++i) {
            auto& u=out.mUserAnims[i];
            Check(u.mControl==out.mUserControls[i]);
            Emit(Bits(u.mTime));
            Emit(Bits(u.mRate));
            Emit(Bits(u.mStartTick));
            Emit(U(u.mId));
        }
    }
    bool UserTimes(U tick,float fraction) { return out.UpdateUserAnimations(tick,fraction); }
    void Snapshot(bool user) {
        auto& controls=user ? out.mUserControls : out.mControls;
        Emit(U(controls.size()));
        for (auto& c:controls) {
            Emit(&c->mFade,7);
            Emit(Bits(c->mSampleTime));
            Emit(Bits(c->mTime));
            Emit(Bits(c->mPreviousTime));
            Emit(Bits(c->mRate));
            Emit(U(c->mMode));
            Emit(U(c->mId));
            Emit(c->mUsePreviousTime);
        }
        Step();
    }
};
} // namespace poseplay
