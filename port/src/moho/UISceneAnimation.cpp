#include "UISceneAnimation.h"
#include "../gpg/FloatMath.h"
#include <climits>
#include <cstring>
#include <utility>

namespace Moho::ui {
namespace {
int Truncate(float x) {
    return x>=-0x1p31f && x<0x1p31f ? int(x):INT_MIN;
}
int Difference(int end,int start) { return int(unsigned(end)-unsigned(start)); }
} // namespace

AnimationValue AnimationValue::Blend(const AnimationValue& a,const AnimationValue& b,float fraction) {
    AnimationValue result;
    result.id=a.id;
    for (unsigned i=0;i<4;++i) {
        const float step=float(Difference(b.edges[i],a.edges[i]))*fraction;
        result.edges[i]=Truncate(step+float(a.edges[i]));
    }
    for (unsigned i=0;i<3;++i)
        result.transform[i]=(b.transform[i]-a.transform[i])*fraction+a.transform[i];
    result.opacity=(b.opacity-a.opacity)*fraction+a.opacity;
    return result;
}

void AnimationValue::Apply(Element& target) const {
    // Only these three virtual overrides consume the animation record.
    // All three write the last float, leaving the layout unchanged.
    if (target.kind==Kind::Button || target.kind==Kind::Image || target.kind==Kind::Bar)
        target.style.opacity=gpg::LoadX87(opacity);
}

const AnimationValue* AnimationKey::Find(unsigned id) const {
    for (const auto& v:values) if (v.id==id) return &v;
    return nullptr;
}

const AnimationKey* AnimationTrack::Previous(int frame) const {
    const AnimationKey* result=nullptr;
    int best=-1;
    for (const auto& key:keys) if (key.frame<frame && key.frame>best) {
        best=key.frame;
        result=&key;
    }
    return result;
}

const AnimationKey* AnimationTrack::Next(int frame) const {
    const AnimationKey* result=nullptr;
    int best=INT_MAX;
    for (const auto& key:keys) if (key.frame>=frame && key.frame<best) {
        best=key.frame;
        result=&key;
    }
    return result;
}

void AnimationTrack::Apply(Scene& scene,int frame) const {
    auto* previous=Previous(frame);
    auto* next=Next(frame);
    if (!previous || !next) {
        auto* only=previous?previous:next;
        if (only) for (const auto& v:only->values)
            if (auto* element=scene.Find(v.id)) v.Apply(*element);
        return;
    }
    // With two bounds the retail code only initializes opacity for
    // destination mode 1. Keep the current value for other modes.
    if (next->mode!=1) return;
    float fraction=float(Difference(frame,previous->frame))/float(Difference(next->frame,previous->frame));
    for (const auto& v:next->values) {
        auto* element=scene.Find(v.id);
        if (!element) continue;
        if (auto* a=previous->Find(v.id)) AnimationValue::Blend(*a,v,fraction).Apply(*element);
    }
}

void SceneAnimation::Update(float seconds) {
    if (state!=Forward && state!=Reverse) return;
    elapsed+=seconds;
    int tick=Truncate(float(rate)*elapsed);
    bool reverse=state==Reverse;
    current=reverse?Difference(last,tick):tick;
    if (reverse?current<=0:current>=last) {
        elapsed=0;
        if (loop) current=reverse?last:0;
        else {
            current=reverse?0:last;
            state=Stopped;
            if (auto callback=finished) callback();
        }
    }
    Apply(current);
}

void SceneAnimation::Play(bool reverse,std::function<void()> onFinish) {
    elapsed=0;
    finished=std::move(onFinish);
    Apply(reverse?last:0);
    state=reverse?Reverse:Forward;
}

void SceneAnimation::Apply(int frame) const {
    if (scene) for (const auto& track:tracks) track.Apply(*scene,frame);
}

SceneAnimation* SceneAnimations::Find(const char* name) const {
    if (name) for (const auto& item:items)
        if (!_stricmp(item->name.c_str(),name)) return item.get();
    return nullptr;
}

void SceneAnimations::Play(const char* name,bool reverse,std::function<void()> onFinish) {
    if (auto* item=Find(name)) item->Play(reverse,std::move(onFinish));
}
void SceneAnimations::Pause(const char* name) {
    if (auto* item=Find(name)) item->Pause();
}
void SceneAnimations::Stop(const char* name) {
    if (auto* item=Find(name)) item->Stop();
}
} // namespace Moho::ui