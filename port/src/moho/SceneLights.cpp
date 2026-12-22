#include "SceneLights.h"
#include "ShaderPrograms.h"
#include "UserMeshSight.h"
#include <cfloat>
#include <cmath>

namespace Moho::draw {
using Wide=long double;
namespace {
gpg::Vector3 LoadVector(gpg::Vector3 v) {
    return {gpg::LoadX87(v.x),gpg::LoadX87(v.y),gpg::LoadX87(v.z)};
}
float Ramp(int index) { return float((Wide(unsigned(index))+.5L)*.125L); }
} // namespace

void SceneLights::Clear() {
    std::lock_guard lock(ids.mMutex);
    // The player owns the whole ID table. Shutdown also retires allocated
    // IDs still waiting for their first frame or for a removal message.
    for (auto& [id,entry]:entries) entry.Detach(lights);
    ids.Clear();
    entries.clear();
    attachments.clear();
    count=0;
}

void SceneLights::Apply(const SimFrame& frame) {
    for (auto& message:frame.mNewLights) Set(message,frame.mTick);
    for (unsigned id:frame.mRemovedLights) Remove(id);
}

const TerrainLight* SceneLights::Find(unsigned id) const {
    auto it=entries.find(id);
    return it==entries.end()?nullptr:&it->second.light;
}

float SceneLights::Entry::Radius() const {
    // The original compares the double-precision age with the first
    // and last key times, then rounds the weight before scaling the radius.
    float weight=1;
    if (std::fabs(fadeIn)>=.001f && age<=fadeIn)
        weight=float((1.L/fadeIn)*age);
    else if (std::fabs(fadeOut)>=.001f && age>=Wide(fadeIn)+duration)
        weight=float(1.L-(Wide(age)-(Wide(fadeIn)+duration))/fadeOut);
    return radius*weight;
}

void SceneLights::Entry::Refit(TerrainLights& tree) {
    gpg::Vector3 half{light.radius,light.radius,light.radius};
    gpg::AxisAlignedBox box{light.position-half,light.position+half};
    if (node) tree.Update(*node,box);
    else node=&tree.Add(light,box);
}

void SceneLights::Entry::Detach(TerrainLights& tree) {
    if (node) tree.Remove(*node);
    node=nullptr;
}

unsigned SceneLights::Create(gpg::Vector3 position,gpg::Vector3 direction,float radius,
                             int index,int tick) {
    DynamicLight light;
    light.id=ids.Allocate();
    light.position=position;
    light.direction=direction;
    light.radius=gpg::LoadX87(radius);
    light.index=index;
    light.duration=-1;
    Set(light,tick);
    return light.id;
}

SceneLights::Entry* SceneLights::ActiveEntry(unsigned id) {
    if (!ids.Active(id)) return nullptr;
    return static_cast<Entry*>(ids.mData.slots[id].data);
}

void SceneLights::SetAttachment(unsigned id,EntId entity,int bone) {
    std::lock_guard lock(ids.mMutex);
    if (auto* item=ActiveEntry(id)) {
        item->entity=entity;
        item->bone=bone;
    }
}
void SceneLights::SetPosition(unsigned id,gpg::Vector3 p) {
    std::lock_guard lock(ids.mMutex);
    if (auto* item=ActiveEntry(id)) {
        item->light.position=LoadVector(p);
        if (item->node) item->Refit(lights);
    }
}
void SceneLights::SetDirection(unsigned id,gpg::Vector3 direction) {
    std::lock_guard lock(ids.mMutex);
    if (auto* item=ActiveEntry(id)) {
        item->light.direction=LoadVector(direction);
        Normalize(item->light.direction);
    }
}
void SceneLights::SetRadius(unsigned id,float radius) {
    std::lock_guard lock(ids.mMutex);
    if (auto* item=ActiveEntry(id)) {
        item->radius=radius;
        item->light.radius=item->Radius();
        if (item->node) item->Refit(lights);
    }
}
void SceneLights::SetIndex(unsigned id,int index) {
    std::lock_guard lock(ids.mMutex);
    if (auto* item=ActiveEntry(id)) item->light.ramp=Ramp(index);
}

void SceneLights::Set(const DynamicLight& input,int tick) {
    std::lock_guard lock(ids.mMutex);
    if (!ids.Active(input.id)) return;
    auto [it,fresh]=entries.try_emplace(input.id);
    auto& item=it->second;
    ids.mData.slots[input.id].data=&item;
    if (fresh) item.created=tick;
    auto& light=item.light;
    light.position=LoadVector(input.position);
    light.direction=LoadVector(input.direction);
    Normalize(light.direction);
    light.ramp=Ramp(input.index);
    item.entity=input.entity;
    item.bone=input.bone;
    item.fadeIn=input.fadeInTime;
    item.duration=input.duration<0 ? FLT_MAX : input.duration;
    item.fadeOut=input.fadeOutTime;
    item.radius=input.radius;
    light.radius=item.Radius();
    if (item.node || (fresh && !item.Attached())) item.Refit(lights);
}

void SceneLights::Remove(unsigned id) {
    std::lock_guard lock(ids.mMutex);
    if (!ids.Active(id)) return;
    auto it=entries.find(id);
    if (it!=entries.end()) it->second.removed=true;
    else ids.Release(id);
}

void SceneLights::Prepare(int tick,float fraction,const Frustum& frustum,
                          const Locate& locate,const Visible& visible) {
    std::lock_guard lock(ids.mMutex);
    count=0;
    if (entries.empty()) return;
    auto order=ids.ActiveIds();
    double now=double((Wide(tick)+fraction)*.1f);
    for (auto id:order) {
        auto it=entries.find(id);
        if (it==entries.end()) continue;
        auto& item=it->second;
        item.age=double(Wide(now)-Wide(item.created)*.1f);
        auto& light=item.light;
        bool attached=false;
        if (item.Attached()) {
            VTransform pose;
            if (locate && locate(item.entity,item.bone,pose)) {
                attached=true;
                light.position=pose.position;
                light.direction=pose.rotation.Rotate({0,0,1});
                Normalize(light.direction);
            } else item.Detach(lights);
        }
        if (item.removed || item.age>Wide(item.fadeOut)+item.duration+item.fadeIn) {
            item.Detach(lights);
            entries.erase(it);
            ids.Release(id);
            continue;
        }
        float radius=item.Radius();
        if (item.Attached() ? attached : std::fabs(radius-light.radius)>.001f) {
            light.radius=radius;
            item.Refit(lights);
        }
        auto p=light.position;
        light.affectsTerrain=visible && visible({p.x-radius,p.z-radius,p.x+radius,p.z+radius});
    }

    // The direction table uses frustum membership independently of fog.
    // Terrain and object queries also require positive sight coverage.
    lights.Cull(frustum);
    for (auto id:order) {
        if (count==directions.size()) break;
        auto it=entries.find(id);
        if (it==entries.end()) continue;
        auto& item=it->second;
        if (!item.node || !item.node->Visible()) continue;
        auto& light=item.light;
        light.index=std::uint8_t(count);
        auto d=light.direction;
        directions[count++]={d.x,d.y,d.z,light.ramp};
    }
}

void SceneLights::Prepare(UserFrameReceiver& receiver,const Camera& camera,float fraction) {
    for (auto& entry:attachments) entry.second.used=false;
    auto locate=[&](EntId id,int bone,VTransform& out) {
        auto it=receiver.Entries().find(id.value);
        if (it==receiver.Entries().end() || !it->second.object) return false;
        auto& slot=attachments[id.value];
        if (slot.owner.Get()!=it->second.object.get()) {
            slot.model.Release();
            slot.owner.Set(it->second.object.get());
        }
        slot.used=true;
        return slot.model.SampleAttachment(it->second,unsigned(receiver.tick),fraction,bone,out);
    };
    UserMeshSight sight{receiver.Player(),receiver.FocusArmy(),receiver.localArmy,receiver.fogOfWar};
    auto* army=receiver.Player().Army(receiver.FocusArmy());
    Prepare(receiver.tick,fraction,camera.world,locate,[&](gpg::Rect2f area) {
        return army && sight.VisibleArea(*army,area);
    });
    for (auto it=attachments.begin();it!=attachments.end();) {
        if (!it->second.used) it=attachments.erase(it);
        else ++it;
    }
}

void SceneLights::Bind(ShaderPrograms& library) const {
    if (count) {
        auto& c=library.Constants();
        c.SetVectorArray(ShaderConstants::Device(),c[ShaderSemantic::LightDirRamp],directions.data(),count);
    }
}
} // namespace Moho::draw
