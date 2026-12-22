#include "LifeBarPass.h"
#include "StrategicIconState.h"
#include "PrimitiveBatch.h"
#include "UnitBlueprint.h"
#include "UserFrame.h"

namespace Moho::draw {
namespace {
bool Show(const UserUnit& unit,const UserOrderContext& orders,
          const LifeBarView& view,const LifeBarSettings& settings) {
    if (unit.mDead || (unit.mFlags698&0x20)) return false;
    auto* bp=unit.mBlueprint ? unit.mBlueprint->AsUnit() : nullptr;
    if (!bp || !bp->mLifeBarRender || bp->mDisplay.mHideLifebars) return false;
    auto* owner=orders.player ? orders.player->Army((unit.mId.value>>20)&255) : nullptr;
    if (int(view.army)>=0 && (!owner || !owner->IsAlly(view.army))) {
        if (!(unit.mFlags698&8)) return false;
        if (!settings.forceEnemy && orders.cursorTarget.Get()!=&unit) return false;
    }
    if (unit.HasState(UNITSTATE_BeingUpgraded)) return false;
    if (unit.mUnitVariable.mFlags68[2] &&
        (!view.showAttached || unit.HasState(UNITSTATE_BeingBuilt))) return false;
    return true;
}
} // namespace

unsigned DrawLifeBars(LifeBarTarget& target,UserFrameReceiver& frame,const UserOrderContext& orders,
                      const LifeBarView& view,const std::vector<UserEntity*>& visible,
                      const LifeBarSettings& settings) {                        // 0xa5fbe0
    const auto& camera=view.camera;
    const float w=float(int(camera.size.x)),h=float(int(camera.size.y));
    auto& batch=target.Queue();
    batch.SetProjection({{{2/w,0,0,0},{0,2/-h,0,0},{0,0,-.5f,0},
                          {-1-1/w,1+1/h,.5f,1}}});
    batch.SetView({{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}});

    const auto& lod=camera.scaled;
    auto p=view.focus;
    const float span=(lod.x*p.x+lod.z*p.z)+lod.y*p.y+lod.w;
    struct Item { UserUnit* unit; gpg::Vector3 position; };
    std::vector<Item> items;
    if (settings.enabled && settings.nisEnabled && span<settings.style.distance) {
        for (auto* entity:visible) {
            auto* unit=dynamic_cast<UserUnit*>(entity);
            if (unit && Show(*unit,orders,view,settings))
                items.push_back({unit,LoadIconPosition(frame.Interpolate(*unit,view.fraction).position)});
        }
    }
    target.Select("TLifeBar");
    for (const auto& item:items) {
        target.White();
        auto anchor=EmitLifeBars(batch,camera,settings.style,*item.unit,item.position,
                                 frame.tick,view.fraction);
        LifeBarLabel labels{target.Font(),settings,camera,*item.unit,item.position,view.suppressLabels};
        auto name=labels.CustomName(anchor);
        labels.GroupNames(HasLabelPoint(name)?name:anchor);
    }
    batch.Flush();
    return unsigned(items.size());
}
} // namespace Moho::draw
