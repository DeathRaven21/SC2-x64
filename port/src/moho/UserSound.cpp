#include "UserSound.h"
#include "AmbientSounds.h"
#include "CameraList.h"
#include "CameraImpl.h"
#include "DrawMath.h"
#include "SoundManager.h"
#include "StatValues.h"
#include "gpg/Str.h"
#include "UserBounds.h"
#include "UserMeshSight.h"
#include "UserResearch.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
struct SoundStat {
    const char* name;
    StatItem* item=nullptr;
    std::uint64_t generation=0;

    void Set(int count) {
        auto& stats=EngineStats::Get();
        std::lock_guard lock(stats.mMutex);
        if (!item || generation!=stats.mRemovalGeneration) {
            bool created=false;
            item=stats.FindUnlocked(name,true,&created);
            if (created) item->SetType(STAT_TYPE_INT);
            SetStatMode(*item,STAT_PULSE_NONE);
            generation=stats.mRemovalGeneration;
        }
        SetStatValue(*item,count);
    }
};

bool Audible(const SSTIEntityVariableData& data,UserBounds& pose,
             const UserMeshSight& sight,float fraction) {
    if (data.mVisibility!=VIZMODE_Intel) return data.mVisibility==VIZMODE_Always;
    auto* army=sight.player.Army(sight.focus);
    if (!army) {
        if (int(sight.local)<0) return true;
        for (auto* ally:sight.player.armies) {
            if (ally && !ally->mVariable.mUnknown160 && ally->mConstant.mIndex!=sight.local &&
                ally->IsAlly(sight.local)) {
                army=ally;
                break;
            }
        }
    }
    return army && sight.VisibleAt(*army,pose.Interpolate(data,fraction).position,1);
}

float ScreenPosition(const CameraImpl& camera,draw::Point2 half,gpg::Vector3 position,int lod) {
    auto p=camera.Project(position);
    float dx=(p.x-half.x)/half.x,dy=(p.y-half.y)/half.y;
    return float(1-draw::Sqrt(dy*dy+dx*dx)+double(int(unsigned(lod)-1u))*.3f);
}
} // namespace

class CAmbientSoundImpl final : public IAmbientSoundHandle,public gpg::DListNode {
public:
    CAmbientSoundImpl(const SSTIEntityVariableData& d,UserBounds& p)           // 0xa9d6e0
        : data(d),pose(p) {}
    ~CAmbientSoundImpl() { Unlink(); }                                         // 0xa9e130
    void Release() override {
        Clear();
        delete this;
    }
    void Tick();                                                              // 0xa9df50
    void Update(const UserMeshSight&,float fraction);                          // 0xa9d8f0

private:
    const SSTIEntityVariableData& data;
    UserBounds& pose;
    bool enabled=false;
    float screen=-1;
    detail::AmbientSounds sounds;

    void Clear() {
        for (auto& item:sounds) item.second.ResetParameters();
        sounds.clear();
    }
};

void CAmbientSoundImpl::Tick() {
    if (!enabled || !data.mStrings) {
        Clear();
        return;
    }
    // This pass advances both iterators, even when their tags differ.
    auto tag=data.mStrings->begin();
    for (auto& item:sounds) {
        if (tag==data.mStrings->end()) break;
        if (tag->first==item.first && screen>0 && !item.second.IsPlaying())
            item.second.Replay();
        ++tag;
    }
}

void CAmbientSoundImpl::Update(const UserMeshSight& sight,float fraction) {
    auto* camera=CameraList::Get().Find("WorldCamera");
    auto& manager=SoundManager::Get();
    int lod=manager.lod;
    draw::Point2 half{};
    if (camera) {
        draw::Point2 origin{};
        camera->GetViewport(origin,half);
        half.x*=.5f;
        half.y*=.5f;
    }
    screen=0;
    enabled=data.mStrings && Audible(data,pose,sight,fraction);
    if (!enabled) return;
    const auto& tags=*data.mStrings;
    auto next=tags.begin();
    auto current=sounds.begin();
    while (next!=tags.end() || current!=sounds.end()) {
        if (current==sounds.end() || (next!=tags.end() && next->first<current->first)) {
            SoundHandle handle;
            if (manager.GetEvent(next->second.c_str(),handle)) {
                handle.Start();
                handle.SetPosition(pose.Interpolate(data,fraction).position);
            }
            current=detail::InsertAmbient(sounds,current,next->first,handle);
            ++next;
            ++current;
        } else if (next==tags.end() || current->first<next->first) {
            current->second.ResetParameters();
            current=sounds.erase(current);
        } else {
            // An unchanged tag keeps its original event even if the path changes.
            auto& handle=current->second;
            auto position=pose.Interpolate(data,fraction).position;
            handle.SetPosition(position);
            if (camera) {
                handle.SetParameter("CAM_ZOOM",camera->Distance());
                if (CUserSoundManagerImpl::useScreenPos) {
                    screen=ScreenPosition(*camera,half,position,lod);
                    handle.SetParameter("SCREENPOS",screen);
                }
            }
            ++current;
            ++next;
        }
    }
}

CUserSoundManagerImpl& CUserSoundManagerImpl::Get() {
    static CUserSoundManagerImpl instance;
    return instance;
}
CUserSoundManagerImpl::~CUserSoundManagerImpl() { ambient.Unlink(); }

AmbientHandle CUserSoundManagerImpl::CreateAmbient(const SSTIEntityVariableData& data,UserBounds& pose) {
    auto* handle=new CAmbientSoundImpl(data,pose);
    handle->MoveToTailOf(&ambient);
    return AmbientHandle(handle);
}

void CUserSoundManagerImpl::TickAmbient() {
    int count=0;
    for (auto* it=ambient.mNext;it!=&ambient;it=it->mNext) {
        static_cast<CAmbientSoundImpl*>(it)->Tick();
        ++count;
    }
    static SoundStat total{"AudioAmbientTotal"};
    total.Set(count);
}

void CUserSoundManagerImpl::UpdateAmbient(const UserMeshSight& sight,float fraction) {
    for (auto* it=ambient.mNext;it!=&ambient;it=it->mNext)
        static_cast<CAmbientSoundImpl*>(it)->Update(sight,fraction);
}

void CUserSoundManagerImpl::Queue(const STISoundRequests& batch) {
    auto& manager=SoundManager::Get();
    if (!locked) {
        Process(1.f);
        if (logDiscarded && manager.log) {
            unsigned discarded=0;
            for (auto& r:requests) if (!r.mFlag35) ++discarded;
            if (discarded) manager.log(gpg::STR_Printf(
                "UserSound: clearing %d unprocessed event requests (of %d total) for perf",
                int(discarded),int(requests.size())).c_str());
        }
        requests.clear();
        processed=0;
    }
    int limit=int((unsigned(manager.lod)+1u)*100u);
    for (auto& request:batch) {
        if (limit<=0) break;
        AppendSoundRequest(requests,request);
        --limit;
    }
    samples[sample++]=int(requests.size());
    if (sample==samples.size()) {
        sample=0;
        unsigned sum=0;
        for (int count:samples) sum+=unsigned(count);
        average=int(sum)/int(samples.size());
    }
}

void CUserSoundManagerImpl::Process(float fraction) {
    if (locked) return;
    auto& manager=SoundManager::Get();
    int lod=manager.lod;
    auto* camera=CameraList::Get().Find("WorldCamera");
    draw::Point2 half{};
    if (camera) {
        draw::Point2 origin{};
        camera->GetViewport(origin,half);
        half.x*=.5f;
        half.y*=.5f;
    }
    unsigned size=unsigned(requests.size());
    unsigned end=fraction>.75f ? size : fraction>0 ? unsigned(double(size)*fraction) : 0;
    for (unsigned i=processed;i<end;++i) {
        auto& r=requests[i];
        if (r.mKind&4) {
            manager.SetAmbientReverb(r.mName);
        } else if (r.mKind&8) {
            if (manager.settings.verbose && manager.log)
                manager.log(gpg::STR_Printf("MUSIC : Activating cue [%s]",r.mName.c_str()).c_str());
            manager.ActivateMusicCue(r.mName);
        } else if (r.mKind&16) {
            manager.SetAudioParameter(r.mName,gpg::LoadX87(r.mUnknown2C));
        } else {
            float screen=camera?ScreenPosition(*camera,half,r.mPosition,lod):0;
            SoundHandle sound;
            if (manager.GetEvent(r.mName.c_str(),sound)) {
                if (r.mKind&1) {
                    // A rejected positional event advances the loop without
                    // advancing the persistent count. Later passes can replay
                    // a different request at the same ordinal.
                    if (screen<-.5f && !(sound.Property("IGNORESCREENPOS")>0)) continue;
                    sound.SetPosition(r.mPosition);
                    if (useScreenPos) sound.SetParameter("SCREENPOS",screen);
                    if (camera) sound.SetParameter("CAM_ZOOM",camera->Distance());
                }
                sound.Start();
            }
        }
        r.mFlag35=true;
        ++processed;
    }
}

void CUserSoundManagerImpl::Update(const UserMeshSight& sight,float fraction) {
    fraction=gpg::LoadX87(fraction);
    UpdateAmbient(sight,fraction);
    gpg::Vector3 position{},velocity{},forward{0,0,1},up{0,1,0};
    if (auto* camera=CameraList::Get().Find("WorldCamera")) {
        const auto& view=camera->View();
        position=view.pose.position;
        auto& row=view.inverseView.row;
        up={row[1][0],row[1][1],row[1][2]};
        forward={-row[2][0],-row[2][1],-row[2][2]};
        draw::Normalize(up);
        draw::Normalize(forward);
    }
    position.y*=listenerYPosMult;
    SoundManager::Get().SetListener(&position,&velocity,&forward,&up);
    Process(fraction);
    static SoundStat avg{"AudioAverageRequests"},total{"AudioTotalRequests"};
    avg.Set(average);
    total.Set(int(requests.size()));
}

void CUserSoundManagerImpl::SetVolume(const std::string& category,float volume) {
    SoundManager::Get().SetCategoryVolume(category.c_str(),gpg::LoadX87(volume));
}
float CUserSoundManagerImpl::GetVolume(const std::string& category) const {
    return gpg::LoadX87(SoundManager::Get().CategoryVolume(category.c_str()));
}
void CUserSoundManagerImpl::MuteEffects(bool muted) { SoundManager::Get().MuteEffects(muted); }
void CUserSoundManagerImpl::Play(const std::string& event) {
    SoundHandle sound;
    if (SoundManager::Get().GetEvent(event.c_str(),sound)) sound.Start();
}
void CUserSoundManagerImpl::JoystickClick() {
    Play("SC2/ZRTS/UI/HUD/snd_generic_joystick_click");
}
} // namespace Moho
