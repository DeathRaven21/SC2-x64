#include "unitdiagnostics_fixture.h"
#include "UnitDiagnostics.h"
#include "UnitQueue.h"
#include "DebugDraw.h"
#include "AnimControl.h"
#include "ScaResource.h"

namespace diagnostics {
using namespace Moho;
using namespace Moho::draw;
struct Native {
    static void Setup() {}
    static void Test(const Sample& s) {
        auto source=RScmResource::Create("actor.scm",gpg::CopyMemBuffer(file.data(),unsigned(file.size())));
        Check(bool(source));
        UserMesh model;
        model.resource=source;
        model.body.emplace();
        model.body->primary=source;
        model.body->animated=Animated();
        model.body->frozen=Frozen();
        std::memcpy(&model.body->axes,s.scale3,12);
        model.scale=s.scale;
        model.tick=s.tick;
        model.fraction=s.fraction;
        std::memcpy(&model.transform,s.root,28);
        if (Animated()) {
            model.pose=CAniPose(s.scale,source);
            model.pose.SetTransform(model.transform);
            for (auto& endpoint:model.body->endpoints)
                endpoint=std::make_shared<CAniPose>(model.pose);
        }
        // Bound static instances retain an empty pose. Unbound ones lack it.
        if (!Animated() && !(trial%2)) model.body.reset();
        UnitQueue queue;
        if (Count()) queue.groups.push_back({{},{&model}});
        if (Count()==3) queue.groups.push_back({{},{&model,&model}});
        DebugDraw draw;
        auto dump=[&] {
            static_assert(sizeof(DebugDraw::Segment)==32);
            Lines(draw.lines.data(),unsigned(draw.lines.size()));
            for (auto& label:draw.labels)
                Label(&label.origin,label.text.c_str(),label.height,label.color);
            draw.Clear();
        };
        DrawModelAxes(queue,draw);
        dump();
        DrawModelBones(queue,draw,Names());
        dump();
        DrawBoneBounds(queue,draw);
        dump();
        model.body->poseDirty=Animated() && !Frozen();
        DrawAnimationLabels(queue,draw);
        dump();
        for (U i=0;i<4 && Animated();++i) {
            scatest::Generate(i+trial);
            auto anim=std::make_shared<RScaResource>();
            auto& bytes=scatest::file;
            Check(anim->Load(Name(i),gpg::CopyMemBuffer(bytes.data(),unsigned(bytes.size()))));
            auto control=std::make_shared<AnimControl>();
            control->mId=Id(i);
            control->mAnimation=anim;
            control->mSampleTime=Time(i);
            control->mFade.mValue=Weight(i);
            if (i<trial%5) model.pose.mInterp.emplace_back().mControl=control;
            if (i>=trial%3) model.pose.mUserAnims.emplace_back().mControl=control;
        }
        DrawAnimationList(queue,draw);
        dump();
        DrawAnimationLabels(queue,draw);
        dump();
    }
};
} // namespace diagnostics

int main(int argc,char** argv) {
    return meshmotion::Run<diagnostics::Native>(argc,argv);
}
