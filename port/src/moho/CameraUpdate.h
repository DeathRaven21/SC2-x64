#pragma once
#include "ScopedWeakPtr.h"
#include "UserUnit.h"
#include "gpg/managed_fastvector.h"
#include <functional>
#include <vector>

namespace Moho {
class CameraImpl;
class SharedRandom;
class SpatialTree;
class STIMap;
struct UserArmyContext;

struct CameraScene {
    const SpatialTree& entities;
    const UserArmyContext& armies;
    unsigned focusArmy;
};

// Weak links enter the front of their owner's chain. When insertion fits
// the existing storage, the two backwards passes determine that order.
template<class T>
void InsertVisibleRange(gpg::managed_fastvector<ScopedWeakPtr<T>>& links,
                        std::size_t at,const ScopedWeakPtr<T>* first,
                        const ScopedWeakPtr<T>* last) {                       // 0x9c6c10
    if (first==last) return;
    const auto old=links.size(),count=std::size_t(last-first);
    if (at>old) throw std::out_of_range("camera visibility position");
    if (at==old || count>links.capacity()-old) {
        links.InsertRange(links.begin()+at,first,last);
        return;
    }
    const auto tail=old-at;
    links.resize(old+count);
    if (tail<count) {
        for (auto j=tail;j<count;++j) links[at+j]=first[j];
        for (auto j=at;j<old;++j) links[j+count]=links[j];
    } else {
        for (auto j=old-count;j<old;++j) links[j+count]=links[j];
        for (auto j=old-count;j>at;--j) links[j+count-1]=links[j-1];          // 0x9c9300
    }
    for (auto j=tail<count?tail:count;j;--j) links[at+j-1]=first[j-1];       // 0x9c9290
}

// One per camera. The scene is borrowed only for the duration of the update,
// while the three weak lists can survive a change of frame or a retirement.
class CameraUpdate {
public:
    void Advance(CameraImpl&,const STIMap&,float fraction,float seconds,       // 0x9be2e0
                 const CameraScene* scene=nullptr,bool cinematic=false,SharedRandom* random=nullptr);
    void RefreshVisibility(const CameraImpl&,float seconds,const CameraScene&); // 0x9bb5b0
    const auto& Entities() const { return entities; }                           // 0x9bb900
    const auto& Units() const { return units; }                                 // 0x9bb910
    const auto& FocusUnits() const { return focused; }                          // 0x9bb920
    std::vector<UserEntity*> Visible() const;

    // The frame clock at +0xc44 also drives the target transition when
    // the camera selects clock 1. Clock 0 uses a supplied frame delta.
    std::function<float()> clock;
    bool useClock=false;
    float lastTime=0,visibilityTime=0,lastRange=0;
private:
    gpg::managed_fastvector_n<ScopedWeakPtr<UserEntity>,40> entities;
    gpg::managed_fastvector_n<ScopedWeakPtr<UserUnit>,40> units,focused;
};
} // namespace Moho
