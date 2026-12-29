#include "StrategicIconPass.h"
#include "Camera.h"
#include "MeshBlueprint.h"
#include "PrimitiveBatch.h"
#include "UnitBlueprint.h"
#include "UserFrame.h"
#include <algorithm>
#include <functional>
#include <optional>
#include <vector>

namespace Moho::draw {
namespace {
bool Paused(const UserUnit& unit) {
    const auto& data=unit.mUnitVariable;
    unsigned state=unsigned(data.mUnknown1C);                                  // 0xa5e340
    unsigned toggles=unsigned(data.mAttributes.mToggleCaps);
    // The shield bit has the opposite sense. Weapon and special toggles
    // are not among the switches which produce a pause indicator.
    return ((state^RULEUTC_ShieldToggle)&toggles&0x17d)!=0 || data.mFlags68[3];
}
bool InBounds(const gpg::Rect2i& area,const gpg::Vector3& position) {
    int x=int(position.x),z=int(position.z);
    return x>=area.x0 && x<area.x1 && z>=area.y0 && z<area.y1;
}
} // namespace

unsigned DrawStrategicIcons(StrategicIconPassTarget& target,StrategicIconState& state,
                            UserFrameReceiver& frame,const UserOrderContext& orders,
                            const StrategicIconFrame& view,const std::vector<UserEntity*>& visible,
                            const StrategicIconSettings& settings) {           // 0xa5ed90
    state.Clear();
    struct Cleanup {
        StrategicIconState& state;
        ~Cleanup() { state.Clear(); }
    } cleanup{state};
    auto& batch=target.Queue();
    const auto& camera=view.camera;
    float w=camera.size.x,h=camera.size.y;
    batch.SetProjection({{{2/w,0,0,0},{0,2/-h,0,0},{0,0,-.5f,0},
                          {-1-1/w,1+1/h,.5f,1}}});
    batch.SetView({{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}});
    const auto& lod=camera.scaled;
    auto p=view.focus;
    float span=(lod.z*p.z+lod.y*p.y)+lod.x*p.x+lod.w;
    auto* focus=frame.Player().Army(orders.view.army);
    StrategicIconView style{camera,focus,state.colors,frame.tick,view.fraction,settings.scale,
                            settings.blinkRate,settings.blinkDuration,view.teamColors};
    // UserOrderContext::Select uses consecutive slots in view.selected.
    // Resolve the weak links once, then look up each visible entity by identity.
    std::vector<const UserEntity*> selection;
    selection.reserve(orders.view.selected.size());
    for (const auto& entry:orders.view.selected)
        if (auto* entity=entry.second.Get()) selection.push_back(entity);
    const std::less<const UserEntity*> before;
    if (!std::is_sorted(selection.begin(),selection.end(),before))
        std::sort(selection.begin(),selection.end(),before);
    std::optional<StrategicIcon> hovered;
    for (auto* entity:visible) {
        if (!entity || entity->mDead || !entity->mBlueprint) continue;
        auto* unit=dynamic_cast<UserUnit*>(entity);
        if (unit && (unit->mFlags698&0x20)) continue;
        auto* owner=frame.Player().Army((entity->mId.value>>20)&255);
        if (!owner) continue;
        bool allied=int(view.army)<0 || owner->IsAlly(view.army);
        bool paused=allied && unit && Paused(*unit);
        bool stunned=unit && unit->mUnitVariable.mUnknown04[2];
        auto position=frame.Interpolate(*entity,view.fraction).position;
        bool local=int(view.army)>=0 && owner==focus;
        if (!local && orders.playable && !InBounds(*orders.playable,position)) continue;
        const auto& data=frame.Entries().at(entity->mId.value).data;
        auto& bp=*entity->mBlueprint;
        auto* unitBP=unit?bp.AsUnit():nullptr;
        bool air=unitBP && unitBP->mAir.mCanFly;
        if (allied) {
            auto parent=frame.Entries().find(data.mUnknown68.value);
            if (parent!=frame.Entries().end() &&
                parent->second.object->HasCategory(orders.rules,"CARRIER")) continue;
        } else if (air && unit->mUnitVariable.mFlags68[2]) continue;
        if (bp.mStrategicIconName.mName.empty() || !settings.nisEnabled ||
            (!settings.enabled && !paused && !stunned)) continue;
        if ((int(view.army)<0 || owner==focus) && entity->mBeingBuilt) continue;

        bool eligible=!unit || (unit->mFlags698&8);
        bool known=!unit || (unit->mFlags698&16);
        int damageTick=view.lastDamageTick ? view.lastDamageTick(*entity) : entity->mLastDamageTick;
        bool hideBase=false;
        if (auto* mesh=data.mMesh) {
            if (!settings.always) {
                bool near=settings.useZoom ? view.distance<settings.zoomDistance
                    : span<std::min(mesh->mIconFadeInZoom,view.maximumDistance*.89f);
                if (near) {
                    if (paused || stunned) hideBase=true;
                    else if (eligible || (known && !bp.Query10())) continue;
                }
            }
            if (!mesh->mShowIconInStrategicMode) hideBase=true;
        }
        bool selected=std::binary_search(selection.begin(),selection.end(),entity,before);
        bool hover=orders.cursorTarget.Get()==entity;
        auto base=SelectIcon(state.icons,*entity,bp,eligible,hover,selected);
        if (!base) continue;
        StrategicIcon icon{*entity,*owner,position,base,paused?state.icons.pause:nullptr,
            stunned?state.icons.stunned:nullptr,data.mStrategicIcon,damageTick,
            allied,paused,stunned,hideBase,false};
        if (hover) {
            icon.position=LoadIconPosition(icon.position);
            hovered.emplace(std::move(icon));
        } else {
            auto layer=selected ? StrategicIconState::Selected
                      : bp.mStrategicIconSortPriority<65 || icon.custom ? StrategicIconState::Priority
                      : air ? StrategicIconState::Air : StrategicIconState::Surface;
            auto& items=state.layers[layer];
            InsertIcon(items,items.size(),std::move(icon));
        }
    }
    target.Select("TStrategicIcon");
    unsigned count=0;
    for (auto layer:{StrategicIconState::Surface,StrategicIconState::Air,
                     StrategicIconState::Priority,StrategicIconState::Selected})
        for (auto& icon:state.layers[layer]) {
            target.Emit(style,icon);
            ++count;
        }
    if (hovered) {
        target.Emit(style,*hovered);
        ++count;
    }
    batch.Flush();
    return count;
}
} // namespace Moho::draw
