#pragma once
#include "sound_mixer.h"
#include "gpg/Time.h"
#include "sound_fixture.h"
#include "../src/moho/SharedRandom.h"

namespace soundtest {
struct Parameter : audio::Parameter {
    int id=0;
    void Set(float value) override { Param(id,value); }
    void Reset() override { std::printf(" reset%d",id); }
};
struct Event : audio::Event,Data {
    audio::Category* categories[5]{};
    Parameter params[3];
    Callback callback=nullptr;
    unsigned State() const override { return state; }
    audio::Category* GetCategory() override { return categories[CategoryIndex()]; }
    bool IntProperty(const char* key,int& result) override { return Property(key,&result); }
    bool FloatProperty(const char* key,float& result) override { return Property(key,&result); }
    bool Priority(float& out) override { return Data::Priority(out); }
    const char* NameProperty() override { return Data::NameProperty(); }
    Parameter* Lookup(int n) { return n<0 ? nullptr : params+n; }
    Parameter* GetParameter(const char* key) override { return Lookup(Find(key)); }
    Parameter* GetParameter(int index) override { return Lookup(Find(index)); }
    int ParameterCount() override { return 3; }
    void SetCallback(Callback fn,U tag) override { callback=fn; SetCallbackId(tag); }
    void SetVolume(float v) override { std::printf(" volume%d:%08x",id,Bits(v)); }
    void Start() override { Play(); }
    void Stop(bool immediate) override { Halt(immediate); }
    void SetPosition(const gpg::Vector3& p) override { point={p.x,p.y,p.z}; }
    void GetPosition(gpg::Vector3& p,gpg::Vector3& v) override { p={point.x,point.y,point.z}; v={}; }
    const char* Name() override { return Data::Name(); }
    void Complete(unsigned type) {
        if (callback) callback(this,type,callbackId);
        if (type==4) callback=nullptr;
    }
};
struct EventSystem : System {
    Event events[6];
    EventSystem() {
        for (int i=0;i<6;++i) {
            auto& e=events[i];
            e.id=i;
            for (int j=0;j<5;++j) e.categories[j]=categories+j;
            for (int j=0;j<3;++j) e.params[j].id=10*i+j;
        }
    }
    int GetEvent(const char* path,unsigned flags,audio::Event*& out) override {
        int index;
        int result=GetStatus(path,flags,index);
        out=events+index;
        return result;
    }
    void Update() override { Frame(); }
    void Profile() override { soundtest::Profile(); }
    int ChannelsPlaying() override { return Channels(); }
};
inline void InitEvents(EventSystem& sys) {
    Init(sys);
    static SharedRandom random(123,0);
    auto& m=Manager();
    m.random=&random;
    m.chanceRandom=Chance;
    // Keep physical counter reads below the prior reading, so each step is one tick.
    gpg::time::gLastTicks=INT64_C(1)<<61;
    gpg::time::gFrequency=8;
    gpg::time::gSecondsPerTick=0.125f;
}
} // namespace soundtest
