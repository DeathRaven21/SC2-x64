#include "UserSound.h"
#include "AmbientSounds.h"
#include "CameraList.h"
#include "CameraImpl.h"
#include "DrawMath.h"
#include "SoundManager.h"
#include "StatValues.h"
#include "UserBounds.h"
#include "UserMeshSight.h"
#include "UserResearch.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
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
    auto& stats=EngineStats::Get();
    std::lock_guard lock(stats.mMutex);
    bool created=false;
    auto* item=stats.FindUnlocked("AudioAmbientTotal",true,&created);
    if (created) {
        item->SetType(STAT_TYPE_INT);
        SetStatMode(*item,STAT_PULSE_NONE);
    }
    SetStatValue(*item,count);
}

void CUserSoundManagerImpl::UpdateAmbient(const UserMeshSight& sight,float fraction) {
    for (auto* it=ambient.mNext;it!=&ambient;it=it->mNext)
        static_cast<CAmbientSoundImpl*>(it)->Update(sight,fraction);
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
