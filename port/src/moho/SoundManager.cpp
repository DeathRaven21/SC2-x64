#include "SoundManager.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include <cmath>
#include <cstring>

namespace Moho {

audio::Settings& audio::Settings::Get() {
    static Settings settings;
    return settings;
}

SoundManager::SoundManager(audio::Settings& config) : settings(config) {
    log=[](const char* text) { gpg::LOG_Printf("%s",text); };
}

SoundManager& SoundManager::Get() {
    static SoundManager manager;
    return manager;
}

bool SoundManager::FindBaseVolume(const std::string& name,float& result) const {
    auto it=baseVolume.find(name);
    if (it==baseVolume.end()) return false;
    result=it->second;
    return true;
}

void SoundManager::SetCategoryVolume(const std::string& name,float scale) {
    if (!system) return;
    if (!banksLoaded) {
        pendingVolume.emplace_back(name,scale);
        return;
    }
    if (auto* category=system->FindCategory(name.c_str())) {
        float base=0;
        if (!FindBaseVolume(name,base)) {
            category->Volume(base);
            baseVolume[name]=base;
        }
        category->SetVolume(base*scale);
    }
}

float SoundManager::CategoryVolume(const std::string& name) {
    float current=0,base;
    if (system) {
        auto* category=system->FindCategory(name.c_str());
        if (category && category->Volume(current) && !FindBaseVolume(name,base))
            baseVolume[name]=current;
    }
    return current;
}

void SoundManager::SetCategoryMute(const std::string& name,bool value) {
    if (system)
        if (auto* category=system->FindCategory(name.c_str())) category->Mute(value);
}

void SoundManager::MuteMaster(bool value) { SetCategoryMute("Master",value); }
void SoundManager::MuteEffects(bool value) {
    SetCategoryMute("SoundFX",value);
    SetCategoryMute("VO",value);
}

void SoundManager::MuteExcept(const std::string& name) {
    if (!system) return;
    const int n=system->CategoryCount();
    for (int i=0;i<n;++i) {
        auto* category=system->GetCategory(i);
        if (category && std::strcmp(category->Name(),name.c_str())) category->Mute(true);
    }
}

void SoundManager::UnmuteAll() {
    if (!system) return;
    const int n=system->CategoryCount();
    for (int i=0;i<n;++i)
        if (auto* category=system->GetCategory(i)) category->Mute(false);
}

void SoundManager::StopAllSounds() {
    if (system)
        if (auto* master=system->FindCategory("master")) master->StopAll();
}

unsigned SoundManager::Duck(float decibels) {
    if (decibels>0) return ~0u;
    float target=float(std::pow(10.,double(decibels)*0.05f));
    std::lock_guard<std::mutex> lock(duckMutex);
    unsigned id=++nextDuck;
    ducks.emplace(id,target);
    if (gain>target) {
        fadeDuration=settings.duckFadeTime;
        fadeFrom=gain;
        fadeTo=target;
        fadeElapsed=0;
    }
    return id;
}

void SoundManager::EndDuck(unsigned id) {
    std::lock_guard<std::mutex> lock(duckMutex);
    if (!ducks.erase(id)) return;
    float target=1,duration=0.15f;
    for (const auto& pair:ducks)
        if (target>pair.second) {
            target=pair.second;
            duration=0.2f;
        }
    fadeTo=target;
    fadeFrom=gain;
    fadeDuration=duration;
    fadeElapsed=0;
}

void SoundManager::AdvanceDuck(float elapsed) {
    std::lock_guard<std::mutex> lock(duckMutex);
    if (gain==fadeTo) return;
    fadeElapsed+=elapsed;
    gain=fadeElapsed>fadeDuration ? fadeTo :
        (fadeTo-fadeFrom)*(fadeElapsed/fadeDuration)+fadeFrom;
}

void SoundManager::Mix(const float* input,float* output,unsigned frames,int channels) const {
    const float level=gain;
    if (!input || channels<=0) return;
    for (unsigned frame=0;frame<frames;++frame)
        for (int channel=0;channel<channels;++channel)
            *output++=*input++*level;
}

void SoundManager::SetAmbientReverb(const std::string& name) {
    if (noReverb || !system) return;
    if (system->FindReverb(name.c_str(),reverb) && reverbEnabled) system->SetReverb(reverb);
}

void SoundManager::EnableReverb(bool enabled) {
    if (!system) return;
    reverbEnabled=enabled;
    system->SetReverb(enabled ? reverb : audio::ReverbOff);
}

void SoundManager::ActivateMusicCue(const std::string& name) {
    if (!system) return;
    auto* music=system->GetMusic();
    int id;
    if (!music || !music->FindCue(name.c_str(),id) || id==musicCue) return;
    musicCue=id;
    if (prompt) prompt->End();
    prompt=music->Prepare(id);
    if (prompt) prompt->Begin();
}

void SoundManager::SetMusicParameter(const std::string& name,float value) {
    if (!system) return;
    int id;
    if (auto* music=system->GetMusic())
        if (music->FindParameter(name.c_str(),id)) music->SetParameter(id,value);
}

void SoundManager::SetAudioParameter(const std::string& name,float value) {
    if (settings.verbose)
        log(gpg::STR_Printf("Setting audio parameter '%s' to value '%f'",name.c_str(),double(value)).c_str());
    parameters[name]=value;
    SetMusicParameter(name,value);
}
} // namespace Moho
