#include "SelectionDragger.h"
#include "Camera.h"
#include "DrawCull.h"
#include "SpatialTree.h"
#include "UnitBlueprint.h"
#include "UserWorldInput.h"
#include <algorithm>
#include <stdexcept>

namespace Moho {
namespace {
// 0xc0f350 counts the weak references common to the two selections.
std::size_t Intersection(const UserSelection& current,const UserSelection& candidates) {
    std::size_t n=0;
    for (const auto& [entity,ref]:candidates) n+=current.count(entity);
    return n;
}
} // namespace

SelectionDragger2D::SelectionDragger2D(const WorldCursor& cursor,int key)
    : mKey(key),mStartX(cursor.feedback.x),mStartY(cursor.feedback.y),
      mOrigin(cursor.valid?cursor.position:gpg::Vector3{}) {}

gpg::Rect2f SelectionDragger2D::Rectangle() const {
    return {std::min(mStartX,mX),std::min(mStartY,mY),
            std::max(mStartX,mX),std::max(mStartY,mY)};
}

draw::Frustum SelectionDragger2D::Frustum(const UserWorldInput& world) const {
    if (!world.selection.camera) throw std::logic_error("selection camera missing");
    return world.selection.camera->Selection(Rectangle());
}

UserSelection SelectionDragger2D::Candidates(const UserWorldInput& world) const {
    UserSelection result;
    if (!mDragging) return result;
    if (!world.selection.scene) throw std::logic_error("selection scene missing");
    gpg::fastvector_n<void*,100> hits;
    world.selection.scene->Query(0x100,Frustum(world),hits);
    for (void* p:hits) {
        auto* entity=static_cast<UserEntity*>(p);
        if (entity && world.CanSelect(entity)) result.try_emplace(entity,entity);
    }
    return result;
}

void SelectionDragger2D::Motion(const UserWorldInput& world,const MauiEvent& event) {
    if (world.mServices.controller) return;
    mX=event.x;
    mY=event.y;
    float dx=mStartX-mX,dy=mStartY-mY;
    // The original compares FSQRT directly to four, before rounding the
    // root to float. The squared comparison preserves that boundary.
    mDragging|=dx*dx+dy*dy>16.f;
    mHighlights=Candidates(world);
}

void SelectionDragger2D::End(UserWorldInput& world,const MauiEvent& event) {
    Motion(world,event);
    world.StopTimers();
    if (world.areaSelection) world.CancelArea();
    if (!mDragging) {
        if (auto* control=event.control.Get(); control && event.button==EMJB_A &&
            event.type==MET_JoystickButtonRelease && (event.modifiers&0x200)) {
            // The control chain gets the controller release first.
            if (world.selection.routeControl ? world.selection.routeControl(event) :
                HandleMauiEvent(*control,event,world.repeater)) return;
        }
        world.Click(event.modifiers);
        return;
    }

    auto candidates=Candidates(world);
    UserSelection next;
    if (event.modifiers&1) {
        next=world.CurrentSelection();
        if (Intersection(next,candidates)<candidates.size()) next.merge(candidates);
        else for (const auto& [entity,ref]:candidates) next.erase(entity);
    } else {
        // Retain just the first nonempty priority bucket. Shift-drag uses
        // the scene hits directly, without either of these visual checks.
        auto frustum=Frustum(world);
        int best=0;
        for (const auto& [entity,ref]:candidates) {
            auto* unit=dynamic_cast<UserUnit*>(ref.Get());
            if (!unit || !unit->mBlueprint) continue;
            const auto movement=unsigned(unit->mUnitVariable.mMovement);
            if (movement-1u>8 && unit->HasState(UNITSTATE_BeingUpgraded)) continue;
            draw::Box3f box;
            if (!world.selection.bounds || !world.selection.bounds(*unit,box)) continue;
            auto* bp=unit->mBlueprint->AsUnit();
            if (!bp) continue;
            box.extent.x*=bp->mSelectionMeshScaleX;
            box.extent.y*=bp->mSelectionMeshScaleY;
            box.extent.z*=bp->mSelectionMeshScaleZ;
            if (!draw::Visible(frustum,box)) continue;
            int priority=std::max(1,bp->mGeneral.mSelectionPriority);
            if (!best || priority<best) {
                next.clear();
                best=priority;
            }
            if (priority==best) next.emplace(entity,ref);
        }
    }
    world.mOrders.Select(next,true);
}

void UserWorldInput::BeginSelection(const MauiEvent& event,const WorldCursor& origin) {
    bool first=!mDrag && !mBuild && !mEdit;
    mDrag=std::make_shared<SelectionDragger2D>(origin,event.keyCode);
    mBuild.reset();
    RestoreEdit();
    if (first && selection.capturePointer) selection.capturePointer(true);
}

void UserWorldInput::CancelSelection() {
    if (!mDrag) return;
    mDrag.reset();
    if (selection.capturePointer) selection.capturePointer(false);
}

bool UserWorldInput::HandleSelection(const MauiEvent& event) {
    // Hold the gesture while UI callbacks run. A callback may cancel the
    // current drag or start another one during selection notification.
    auto drag=mDrag;
    if (event.type==MET_MouseMotion) {
        drag->Motion(*this,event);
        return true;
    }
    if ((event.type!=MET_ButtonRelease && event.type!=MET_JoystickButtonRelease) ||
        event.keyCode!=drag->Key()) return false;
    try {
        drag->End(*this,event);
    } catch (...) {
        if (mDrag==drag) CancelSelection();
        throw;
    }
    if (mDrag==drag) CancelSelection();
    return true;
}
} // namespace Moho
