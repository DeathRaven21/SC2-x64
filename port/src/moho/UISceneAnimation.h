#pragma once
#include "UIScene.h"
#include "SimVectorCount.h"
#include <functional>

namespace Moho::ui {
struct AnimationValue {
    unsigned id=0;
    std::array<int,4> edges{};                                                 // left, right, top, bottom
    std::array<float,3> transform{};
    float opacity=0;

    static AnimationValue Blend(const AnimationValue&,const AnimationValue&,float); // 0xb0f610
    void Apply(Element&) const;                                               // +0x20
};
struct AnimationKey {
    int mode=0,frame=0;
    std::vector<AnimationValue> values;
    const AnimationValue* Find(unsigned id) const;                             // 0xb0f5e0
};
struct AnimationTrack {
    std::vector<AnimationKey> keys;
    const AnimationKey* Previous(int frame) const;                             // 0xb0f710
    const AnimationKey* Next(int frame) const;                                 // 0xb0f760
    void Apply(Scene&,int frame) const;                                       // 0xb0f2c0
};

struct SceneAnimation {
    enum State { Forward,Reverse,Paused,Stopped };
    std::string name;
    int rate=0;
    bool loop=false;
    int last=0;
    std::vector<AnimationTrack> tracks;
    Scene* scene=nullptr;
    State state=Stopped;
    int current=0;
    float elapsed=0;
    std::function<void()> finished;

    void Update(float seconds);                                               // 0xb0f170
    void Play(bool reverse,std::function<void()> onFinish={});                // 0xb0f230
    void Pause() { state=Paused; }                                            // 0xb0f270
    void Stop() { elapsed=0;state=Stopped; }                                  // 0xb0f280
    void Apply(int frame) const;                                              // 0xb0f290
};

struct SceneAnimations {
    std::vector<std::unique_ptr<SceneAnimation>> items;
    void Insert(std::size_t index,std::unique_ptr<SceneAnimation> item) {       // 0xb21780
        if (items.size()==items.capacity())
            items.reserve(SimVectorAppendCapacity<4>(items.size()));
        items.insert(items.begin()+index,std::move(item));
    }
    SceneAnimation* Find(const char* name) const;                              // 0xb21400
    void Play(const char* name,bool reverse,std::function<void()> onFinish={}); // 0xb212f0
    void Pause(const char* name);                                             // 0xb21340
    void Stop(const char* name);                                              // 0xb21360
};
} // namespace Moho::ui