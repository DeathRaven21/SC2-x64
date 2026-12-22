#include "StretchCursor.h"
#include "Camera.h"
#include "SpatialTree.h"
#include "UserFrame.h"
#include "UserSelectionInsert.h"
#include "UserWorldInput.h"

namespace Moho {
namespace {
void PaintHits(UserWorldInput& world,float radius,SpatialTree::Results& hits) {
    auto& view=world.Orders().view;
    gpg::Rect2f box{view.pointerX-radius,view.pointerY-radius,
                    view.pointerX+radius,view.pointerY+radius};
    auto* scene=world.selection.scene;
    if (!scene) return;
    scene->Query(gpg::Sphere{view.cursor,radius},hits);
    if (world.selection.camera)
        scene->Query(0x100,world.selection.camera->Selection(box),hits);
}

bool HasVisual(const WorldSelection& selection,const UserUnit& unit) {
    auto& bounds=selection.bounds;
    draw::Box3f box;
    return bounds && bounds(unit,box);
}

bool Live(UserSelection& painted) {
    auto it=painted.begin();
    while (it!=painted.end() && !it->second.Get()) it=painted.erase(it);
    return it!=painted.end();
}
} // namespace

void UIReticleManager::PaintArea() {
    if (!host.controller && !host.input.right) {
        SetArea(0);
        return;
    }
    if (!host.world) return;
    auto& world=*host.world;
    auto& orders=world.Orders();
    auto& services=world.Services();
    float distance=world.camera?world.camera->Distance():paint.minZoom;
    paint.radius=(distance-paint.minZoom)/(paint.maxZoom-paint.minZoom)*
                 (paint.maxRadius-paint.minRadius)+paint.minRadius;
    gpg::fastvector_n<void*,100> hits;
    PaintHits(world,paint.radius,hits);
    auto selected=world.CurrentSelection();
    bool added=false,issued=false;
    for (auto* object:hits) {
        auto* entity=static_cast<UserEntity*>(object);
        auto* unit=entity?entity->ToUserUnit():nullptr;
        if (!unit) continue;
        auto category=[&](const char* name) { return unit->HasCategory(orders.rules,name); };
        if (AreaMode()==1) {
            unsigned move=unsigned(unit->mUnitVariable.mMovement);
            if (move-1u>8 && unit->HasState(UNITSTATE_BeingUpgraded)) continue;
            if (!HasVisual(world.selection,*unit) || Owner(*unit)!=FocusArmy()) continue;
            if (category("STRUCTURE") || category("ENGINEER") || category("COMMAND")) continue;
            InsertUserSelection(selected,unit,unit);
            added=true;
        } else if (AreaMode()==2) {
            auto* owner=Owner(*unit);
            auto* focus=FocusArmy();
            // Attack painting tests the target army's view of the player.
            // IsEnemy() for the cursor above uses the opposite direction.
            if (!owner || !focus || !owner->IsEnemy(focus->mConstant.mIndex)) continue;
            if (painted.count(unit) || unit->mDead) continue;
            if (!category("SELECTABLE") && !category("FERRYBEACON") && category("UNTARGETABLE"))
                continue;
            auto carrier=orders.entities.find(unit->mAttachedTo.value);
            if (carrier!=orders.entities.end() && carrier->second &&
                carrier->second->HasCategory(orders.rules,"CARRIER")) continue;
            if ((unit->mFlags698&0x20) || !unit->IsSelectable(orders.rules)) continue;

            bool allowed=false;
            for (auto& entry:selected) {
                auto* source=entry.second.Get();
                auto* attacker=source?source->ToUserUnit():nullptr;
                if (!attacker) continue;
                if (host.canAttack?host.canAttack(*attacker,*unit):world.View().CanAttack(*attacker,unit,false)) {
                    allowed=true;
                    break;
                }
            }
            if (!allowed) continue;
            auto current=world.CurrentSelection();
            SUnitCommand order(current.size()>1?UNITCOMMAND_FormAttack:UNITCOMMAND_Attack);
            order.SetFormation(services.formationId,services.orientation,services.scale);
            order.mTarget={STITARGET_Entity,unit->mId,{}};
            bool clear=!Live(painted);
            if (host.issueAttack) host.issueAttack(current,order,clear);
            else orders.Issue(current,order,clear,false);
            InsertUserSelection(painted,unit,unit);
            orders.SetHighlighted(painted);
            issued=true;
        }
    }
    if (AreaMode()==1 && added) orders.Select(selected,true);
    if (issued && services.sound)
        services.sound("SC2/UI/Controller/snd_UI_controler_paint_attack_confirmation");
}
} // namespace Moho
