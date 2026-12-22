#include "sceneanim_fixture.h"
#include "../src/moho/UISceneAnimation.h"

namespace sceneanim {
using namespace Moho::ui;
struct Native {
    Case t;
    Scene scene;
    Element elements[6];
    SceneAnimations list;
    SceneAnimation* animation;
    AnimationValue Make(U j,U k,U n) const {
        AnimationValue value;
        value.id=t.Target(j,k,n);
        for (U m=0;m<4;++m) value.edges[m]=int(t.Lane(j,k,n,m));
        for (U m=0;m<3;++m) value.transform[m]=Float(t.Lane(j,k,n,4+m));
        value.opacity=Float(t.Lane(j,k,n,7));
        return value;
    }
    explicit Native(Case trial):t(trial) {
        auto& object=list.items.emplace_back(std::make_unique<SceneAnimation>());
        animation=object.get();
        object->name="Move";
        object->rate=t.Rate();
        object->last=t.Last();
        object->loop=t.Loop();
        object->scene=&scene;
        for (U j=0;j<t.Tracks();++j) {
            auto& track=object->tracks.emplace_back();
            for (U k=0;k<t.Count(j);++k) {
                auto& key=track.keys.emplace_back();
                key.mode=1;key.frame=t.Frame(j,k);
                for (U n=0;n<t.Values(j,k);++n) key.values.push_back(Make(j,k,n));
            }
        }
        for (U n=0;n<6;++n) {
            auto& item=elements[n];
            item.id=n+100;
            item.order=int(n);
            constexpr Kind kinds[]={Kind::Image,Kind::Button,Kind::Group,Kind::Bar,Kind::Label,Kind::Image};
            item.kind=kinds[n];
            scene.AddLayer(item);
        }
        Check(!list.Find("missing") && list.Find("mOvE")==animation);
        list.Pause("missing");
        list.Play("missing",false);
        list.Stop("missing");
    }
    void Lookup(int frame) {
        for (auto& track:animation->tracks) {
            auto id=[&](const AnimationKey* key){ return key?int(key-track.keys.data()):-1; };
            std::printf(" %d/%d",id(track.Previous(frame)),id(track.Next(frame)));
            for (auto& key:track.keys) {
                auto* value=key.Find(103);
                std::printf(",%d",value?int(value-key.values.data()):-1);
            }
        }
        animation->Apply(frame);
        Dump();
    }
    void Interpolate(float fraction) {
        auto v=AnimationValue::Blend(Make(0,0,0),Make(1,5,1),fraction);
        for (int x:v.edges) Value(U(x));
        for (float x:v.transform) Value(Bits(x));
        Value(Bits(v.opacity));
    }
    void Play(bool reverse) {
        auto f=t.Callback()?Callback:nullptr;
        if (t.Named()) list.Play("MOVE",reverse,f);
        else animation->Play(reverse,f);
    }
    void Pause() { if (t.Named()) list.Pause("move");else animation->Pause(); }
    void Stop() { if (t.Named()) list.Stop("Move");else animation->Stop(); }
    void Update(float delta) { animation->Update(delta); }
    void Dump() {
        Log(animation->state,U(animation->current),animation->elapsed);
        for (auto& e:elements) Value(Bits(e.style.opacity));
    }
};

void NonLinear() {
    Scene scene;
    Element image;
    image.id=7;
    image.kind=Kind::Image;
    image.style.opacity=.375f;
    scene.AddLayer(image);
    AnimationTrack track;
    track.keys={{1,0,{{7,{},{},.25f}}},{0,4,{{7,{},{},.5f}}}};
    track.Apply(scene,2);
    Check(image.style.opacity==.375f);
    track.Apply(scene,8);
    Check(image.style.opacity==.5f);
}
} // namespace sceneanim
int main(int argc,char** argv) {
    sceneanim::NonLinear();
    return sceneanim::Run<sceneanim::Native>(argc,argv);
}