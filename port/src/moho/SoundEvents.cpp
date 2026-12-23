#include "SoundManager.h"
#include "SharedRandom.h"
#include "StatValues.h"
#include "gpg/Str.h"
#include "GameTime.h"
#include <cstdlib>
#include <limits>

namespace Moho {
namespace {
void OnEvent(audio::Event* event,unsigned type,unsigned id) {                 // 0x511f80
    if (type!=4) return;
    auto& manager=SoundManager::Get();
    manager.voice.compare_exchange_strong(event,nullptr);
    if (id) manager.EndDuck(id);
}

void CountPlaying(int channels) {
    static StatItem* item=nullptr;                                          // 0x18f82fc
    static uint64_t generation=0;
    auto& stats=EngineStats::Get();
    std::lock_guard<gpg::TimedMutex> lock(stats.mMutex);
    if (!item || generation!=stats.mRemovalGeneration) {
        bool created=false;
        item=stats.FindUnlocked("Audio_NumberPlaying",true,&created);
        if (created) item->SetType(STAT_TYPE_INT);
        SetStatMode(*item,STAT_PULSE_NONE);
        generation=stats.mRemovalGeneration;
    }
    SetStatValue(*item,channels);
}

} // namespace

double SoundManager::Timestamp() {                                                        // 0x518230
    return GameSeconds();
}

bool SoundManager::AdmitVoice(audio::Event* event) {
    if (!settings.enforceVOLimit) return true;
    auto* category=event ? event->GetCategory() : nullptr;
    if (!system || category!=system->FindCategory("VO") || !event) return true;
    if (auto* previous=voice.load()) {
        float current=0,candidate=0;
        previous->Priority(current);
        event->Priority(candidate);
        if (!(current>=candidate)) return false;
        if (settings.logOverride) {
            previous->NameProperty();
            event->NameProperty();
        }
        previous->Stop(false);
    }
    voice=event;
    return true;
}

bool SoundManager::CheckChance(audio::Event* event) const {
    if (!event) return false;
    int base=0;
    if (!event->IntProperty("PlayChance",base)) return true;
    const double scale=1.-0.3*double(int32_t(uint32_t(lod)-1));
    const double value=scale*base;
    const int chance=value>=-2147483648. && value<2147483648. ?
        int(value) : std::numeric_limits<int>::min();
    return (chanceRandom ? chanceRandom() : std::rand())%100<=chance;
}

bool SoundManager::CheckLOD(audio::Event* event) const {
    if (!event) return false;
    int threshold=4;
    event->IntProperty("LOD",threshold);
    return threshold>lod;
}

bool SoundManager::GetEvent(const char* path,SoundHandle& result) {
    if (!system || settings.disabled) return false;
    // Replay passes a pointer into the current handle's name.
    std::string name(path);
    audio::Event* event=nullptr;
    const int status=system->GetEvent(name.c_str(),settings.eventDelay ? 1 : 0,event);
    if ((!status || status==0x54) && settings.logEvents && log)
        log(gpg::STR_Printf("FMOD::EventSystem::getEvent(\"%s\"): timestamp [%f]",
                            name.c_str(),Timestamp()).c_str());
    if (status || !CheckLOD(event)) event=nullptr;
    // Voice arbitration precedes PlayChance and can retain a silent voice.
    if (!AdmitVoice(event) || !CheckChance(event)) event=nullptr;
    result.event=event;
    result.owner=event?event->Retain():nullptr;
    if (event)
        for (const auto& pair:parameters) result.SetParameter(pair.first,pair.second);
    result.name=std::move(name);
    return true;
}

void SoundManager::Update(float elapsed) {
    if (!system || settings.disabled) return;
    if (settings.eventDelay) {
        for (auto it=waiting.begin();it!=waiting.end();) {
            auto* event=*it;
            const unsigned state=event->State();
            if (state&1) event->Start();
            else if (state&2) { ++it; continue; }
            it=waiting.erase(it);
        }
    }
    AdvanceDuck(elapsed);
    auto& stream=random ? *random : SharedRandom::Get();
    SetMusicParameter("RANDOM",stream.Range(0,100));
    system->Update();
    if (profileAudio) system->Profile();
    CountPlaying(system->ChannelsPlaying());
}

void SoundManager::AppendLabels(std::vector<SoundLabel>& labels) const {
    const auto snapshot=events;
    for (auto* event:snapshot) {
        if (!event || !(event->State()&16)) continue;
        gpg::Vector3 position{},velocity{};
        event->GetPosition(position,velocity);
        if (const char* name=event->Name())
            labels.push_back({position,name,10,-1});                       // 0x50f550
    }
}

bool SoundHandle::IsPlaying() const { return event && (event->State()&16); }
void SoundHandle::SetPosition(const gpg::Vector3& position) {
    if (event) event->SetPosition(position);
}
void SoundHandle::SetParameter(const std::string& key,float value) {
    if (event)
        if (auto* p=event->GetParameter(key.c_str())) p->Set(value);
}
float SoundHandle::Property(const std::string& name) const {
    float value=0;
    if (event) event->FloatProperty(name.c_str(),value);
    return value;
}
void SoundHandle::Start() {
    if (!event) return;
    auto& manager=SoundManager::Get();
    if (manager.settings.eventDelay && !(event->State()&1)) {
        manager.waiting.push_back(event);                                   // 0x50f910
        return;
    }
    float decibels=0;
    unsigned id=0;
    if (manager.CategoryVolume("VO")>0 && event->FloatProperty("Duck",decibels))
        id=manager.Duck(decibels);
    event->SetCallback(OnEvent,id);
    event->Start();
}
void SoundHandle::Replay() {
    SoundManager::Get().GetEvent(name.c_str(),*this);
    Start();
}
void SoundHandle::Stop(bool immediate) {
    if (!event) return;
    event->Stop(immediate);
    event=nullptr;
    owner.reset();
}
void SoundHandle::ResetParameters() {
    if (!event) return;
    const int count=event->ParameterCount();
    for (int i=0;i<count;++i)
        if (auto* p=event->GetParameter(i)) p->Reset();
}
} // namespace Moho
