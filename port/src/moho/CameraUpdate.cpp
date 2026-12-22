#include "CameraUpdate.h"
#include "CameraImpl.h"
#include "SpatialTree.h"
#include "UserResearch.h"

namespace Moho {
namespace {
template<class T> void Append(gpg::managed_fastvector<ScopedWeakPtr<T>>& list,T* entity) {
    ScopedWeakPtr<T> link;
    link.WeakLink::Set(&static_cast<UserEntity*>(entity)->mWeakHead);
    InsertVisibleRange(list,list.size(),&link,&link+1);
}
} // namespace

void CameraUpdate::Advance(CameraImpl& camera,const STIMap& map,float fraction,float seconds,
                           const CameraScene* scene,bool cinematic,SharedRandom* random) {
    const bool gameTime=camera.gameClock==1 || useClock;
    const auto& source=gameTime && camera.tracking.clock ? camera.tracking.clock : clock;
    auto readGameTime=[&] {
        if (source) return source();
        if (camera.clocks[1]) return float(camera.clocks[1]->Time());
        return lastTime+seconds;
    };
    if (gameTime && (source || camera.clocks[1])) seconds=readGameTime()-lastTime;
    camera.Advance(map,fraction,seconds);
    camera.RefreshView(camera.Table().State() ? std::nullopt : std::optional{cinematic},random);
    if (scene) RefreshVisibility(camera,seconds,*scene);
    lastTime=readGameTime();
}

void CameraUpdate::RefreshVisibility(const CameraImpl& camera,float seconds,const CameraScene& scene) {
    visibilityTime+=seconds;
    if (!(visibilityTime>.5f || (visibilityTime>.2f && lastRange!=camera.TargetDistance()))) return;
    lastRange=camera.TargetDistance();
    visibilityTime=0;
    entities.ResetStorage();
    units.ResetStorage();
    focused.ResetStorage();
    const auto* focus=scene.armies.Army(scene.focusArmy);
    gpg::fastvector_n<void*,100> hits;
    scene.entities.QueryView(0x900,camera.View(),nullptr,hits);                  // 0x9c5cd0
    for (auto* hit:hits) {
        auto* entity=static_cast<UserEntity*>(hit);
        if (!entity || entity->mDead) continue;
        Append(entities,entity);
        if (auto* unit=dynamic_cast<UserUnit*>(entity)) {
            Append(units,unit);
            const auto index=(unit->mId.value>>20)&255;
            const auto* owner=index==255 ? nullptr : scene.armies.Army(index);
            // The original compares the army pointers even in observer mode.
            if (focus==owner) Append(focused,unit);
        }
    }
}

std::vector<UserEntity*> CameraUpdate::Visible() const {
    std::vector<UserEntity*> result;
    result.reserve(entities.size());
    for (const auto& item:entities) if (auto* entity=item.Get()) result.push_back(entity);
    return result;
}
} // namespace Moho
