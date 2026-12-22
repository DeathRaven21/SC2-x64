#include "StretchCursor.h"
#include "Camera.h"
#include "ConstructionController.h"
#include "DrawBox.h"
#include "HudReticle.h"
#include "LuaTable.h"
#include "UserCommandMode.h"
#include "UserFrame.h"
#include "UserWorldInput.h"

namespace Moho {
namespace {
bool ValidCommand(const WorldOrderEvent& action) {
    return action.kind==WorldOrderEvent::Command && action.action!=RULEUCC_Invalid;
}
void Show(ui::Element* item,bool visible=true) {
    if (item) item->SetVisible(visible);
}
} // namespace

void UIReticleManager::UpdateIcon(const WorldOrderEvent& event) {
    if (!icon || !ValidCommand(event) || unsigned(event.action)==cursorId) return;
    auto action=event.action;
    auto* type=gpg::RTYPE_Of<ERuleBPUnitCommandCaps>();
    auto key=type?type->GetLexical({&action,type}):std::string();
    icon->SetVisible(true);
    if (key.empty() || !LuaIsTable(orders)) return;
    auto definition=LuaRawField(orders,key.c_str());
    auto texture=ui::HudOrderValue(definition,"cursorId");
    if (!texture) {
        auto bitmap=ui::HudOrderValue(definition,"bitmapId");
        if (!bitmap) return;
        texture="/textures/ui/common/icons/orders/360_hd_"+*bitmap+"_u.dds";
    }
    icon->style.image.SetTexture(*icon,host.device,texture->c_str(),host.textures);
}

void UIReticleManager::FloatButton(const UserEntity& entity) {
    if (!floatingY) return;
    floatingY->SetVisible(true);
    auto& input=*host.world;
    auto* frame=input.Orders().view.frames;
    auto p=frame?frame->Interpolate(entity,frame->fraction).position:entity.mPosition;
    auto* unit=entity.ToUserUnit();
    draw::Box3f box;
    if (unit && input.selection.bounds && input.selection.bounds(*unit,box))
        p.y=draw::Enclose(box).high.y;
    p.y+=floatOffset;
    if (!host.projectButton && !input.selection.camera) return;
    auto screen=host.projectButton?host.projectButton(p):input.selection.camera->Project(p);
    auto& r=floatingY->rect;
    int w=r.x1-r.x0,h=r.y1-r.y0;
    int x=int(screen.x-float(w/2)),y=int(screen.y-float(h/2));
    floatingY->SetRect({x,y,x+w,y+h},true);
}

void UIReticleManager::UpdateController() {
    for (auto* item:{buttonA,buttonX,buttonY,floatingY,icon,unselected,selected,attack})
        Show(item,false);
    for (auto* item:overlays) Show(item,false);
    for (auto* item:pointers) Show(item,false);
    if (AreaMode()) return;
    auto* focus=FocusArmy();
    if (!focus) return;
    auto& input=*host.world;
    auto& client=input.Orders();
    auto& view=client.view;
    auto* entity=Target();
    if (!entity) entity=client.cursorTarget.Get();
    auto* owner=entity?Owner(*entity):nullptr;
    if (!owner) entity=nullptr;

    auto command=GetUserCommandMode(view.lua);
    auto context=[&]() {
        WorldCursor cursor;
        cursor.valid=true;
        cursor.position=view.cursor;
        cursor.feedback={view.pointerX,view.pointerY,0};
        cursor.target.Set(client.cursorTarget.Get());
        if (host.context) return host.context(cursor);
        return input.View().ContextEvent(cursor,0,input.Services(),true);
    };
    auto first=context();
    bool modal=!command.name.empty();
    bool forceAttack=modal && ui::HudReticle(host.hudOrders?*host.hudOrders:orders,
                                             unsigned(first.action),"Attack");
    unsigned index=focus->mConstant.mIndex;
    bool friendly=owner==focus;
    bool attackTarget=forceAttack || (!modal && owner && owner->IsEnemy(index));
    pointer=0;
    if (owner) {
        if (friendly || owner->IsAlly(index)) pointer=1;
        else if (owner->IsNeutral(index)) pointer=3;
        else if (attackTarget) pointer=2;
    }
    Show(pointers[pointer]);

    auto selection=input.CurrentSelection();
    if (selection.empty()) Show(unselected);
    else if (attackTarget || host.viewMode==1 || host.viewMode==2) Show(attack);
    else Show(selected);

    auto available=[&]() {
        if (host.available) return host.available();
        return host.construction && host.construction->Available(client,false);
    };
    auto refresh=[&]() {
        if (host.refreshBuilders) return host.refreshBuilders();
        if (!host.construction) return 0u;
        host.construction->RefreshBuilders(client);
        return unsigned(host.construction->builders.size());
    };
    bool floating=false;
    if (selection.empty()) {
        mode=friendly?3:0;
        if (friendly) {
            Show(buttonA);
            floating=available();
        }
    } else {
        if (attackTarget) {
            mode=2;
            if (ValidCommand(context())) Show(buttonX);
        } else {
            mode=1;
            if (friendly && !selection.count(entity)) {
                Show(buttonA);
                floating=available();
            }
            // An unselected builder is checked again after the first query
            // succeeds. Each query rebuilds the construction selection.
            if (!floating && refresh()==1) Show(buttonY);
            else if (friendly) floating=available();
            Show(buttonX);
        }
        UpdateIcon(context());
    }
    if (floating && entity) FloatButton(*entity);

    bool a=buttonA && buttonA->visible;
    bool x=buttonX && buttonX->visible;
    bool y=buttonY && buttonY->visible;
    Show(overlays[0],a);
    Show(overlays[1],x);
    Show(overlays[2],y || floating);
    Show(overlays[3],modal);
    auto alpha=[&](ui::Element* item,bool enabled,bool down) {
        if (item) item->style.opacity=enabled?(down?downAlpha:upAlpha):disabledAlpha;
    };
    auto& group=buttons[mode];
    alpha(group.a,a,host.input.a);
    alpha(group.x,x,host.input.x);
    alpha(group.y,y || floating,host.input.y);
}
} // namespace Moho
