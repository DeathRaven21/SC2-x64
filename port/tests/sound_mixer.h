#pragma once
#include "../src/moho/SoundManager.h"
#include "sound_trace.h"

namespace soundtest {
using namespace Moho;
struct Category final : audio::Category {
    int id=0;
    const char* Name() const override { return Description(id); }
    bool Volume(float& value) override { return ReadVolume(id,value); }
    void SetVolume(float value) override { WriteVolume(id,value); }
    void Mute(bool value) override { soundtest::Mute(id,value); }
    void StopAll() override { std::printf(" H%d",id); }
};
struct Prompt final : audio::Prompt {
    void Begin() override { std::printf(" B"); }
    void End() override { std::printf(" E"); }
};
struct Music final : audio::Music {
    Prompt prompt;
    bool FindCue(const char* name,int& id) override { return (id=Lookup(name,true))!=0; }
    audio::Prompt* Prepare(int id) override { return soundtest::Prepare(id) ? &prompt : nullptr; }
    bool FindParameter(const char* name,int& id) override { return (id=Lookup(name,false))!=0; }
    void SetParameter(int id,float value) override { Param(id,value); }
};
struct System : audio::Mixer {
    Category categories[5];
    Music music;
    System() { for (int i=0;i<5;++i) categories[i].id=i; }
    audio::Category* FindCategory(const char* name) override {
        int i=CategoryId(name);
        return i<0 ? nullptr : categories+i;
    }
    int CategoryCount() override { return 5; }
    audio::Category* GetCategory(int id) override {
        return id==3 && (attempt&1) ? nullptr : categories+id;
    }
    audio::Music* GetMusic() override { return noMusic ? nullptr : &music; }
    bool FindReverb(const char* name,audio::Reverb& preset) override { return Reverb(name,&preset); }
    void SetReverb(const audio::Reverb& preset) override { Apply(&preset); }
};
inline SoundManager& Manager() { return SoundManager::Get(); }
inline void Init(System& system) {
    auto& m=Manager();
    m.system=&system;
    m.log=Trace;
}
} // namespace soundtest
