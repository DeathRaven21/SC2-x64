#include "StretchCursor.h"
#include "StrategicView.h"
#include "UISceneCheckbox.h"
#include "UserResearch.h"
#include "UserWorldInput.h"

namespace Moho {
namespace {
void MoveCenter(ui::Element& e,int x,int y) {
    int width=e.rect.x1-e.rect.x0,height=e.rect.y1-e.rect.y0;
    int left=x-width/2,top=y-height/2;
    e.SetRect({left,top,left+width,top+height},true);
}
auto Live(UserSelection& units,UserSelection::iterator it) {
    while (it!=units.end() && !it->second.Get()) it=units.erase(it);
    return it;
}
} // namespace

bool UIReticleManager::Overlay() const {
    auto* view=host.strategic;
    return view && view->foreground && !view->fading && view->foreground->visible;
}

const IArmy* UIReticleManager::FocusArmy() const {
    if (!host.world) return nullptr;
    auto& orders=host.world->Orders();
    return orders.player?orders.player->Army(orders.view.army):nullptr;
}

const IArmy* UIReticleManager::Owner(const UserEntity& e) const {
    auto* player=host.world?host.world->Orders().player:nullptr;
    return player?player->Army((e.mId.value>>20)&255u):nullptr;
}

bool UIReticleManager::IsEnemy() const {
    auto* focus=FocusArmy();
    auto* entity=Target();
    if (!focus || !entity) return false;
    auto* army=Owner(*entity);
    return army && focus->IsEnemy(army->mConstant.mIndex);
}

bool UIReticleManager::HasEnemyTarget() const {
    return (Overlay()?Widget()!=nullptr:Target()!=nullptr) && IsEnemy();
}

void UIReticleManager::Dash(bool enemy) {
    if (!connector) return;
    auto& image=connector->style.image;
    image.tiled=false;
    auto* path=enemy?"/textures/ui/common/360/sd/ingame/stretch_cursor/stretch_dash_enemy.dds":
                     "/textures/ui/common/360/sd/ingame/stretch_cursor/stretch_dash.dds";
    image.SetTexture(*connector,host.device,path,host.textures);
}

void UIReticleManager::Center() {
    if (!host.controller || !Visible() || !panel.enabled) return;
    if (Target()) {
        if (connector) connector->SetVisible(true);
        Dash(IsEnemy());
    } else if (!Widget()) {
        if (stretch) MoveCenter(*stretch,int(host.width/2),int(host.height/2));
        if (connector) connector->SetVisible(false);
    }
}

void UIReticleManager::Position(int x,int y) {
    if (Overlay()) {
        auto& view=*host.strategic;
        overlayTarget=nullptr;
        view.ClearHover();
        auto* group=view.Nearest(x,y);
        if (group && group->visible && host.widget) overlayTarget=host.widget(*group);
        if (overlayTarget) {
            if (!overlayTarget->checked) {
                ui::SceneCheckbox checkbox;
                checkbox.device=host.device;
                checkbox.textures=host.textures;
                checkbox.SetState(*overlayTarget,1);
                if (auto* active=view.Find(group->id)) active->hover=1;
            }
            if (stretch) stretch->SetRect(overlayTarget->rect,true);
            ResetDash();
        } else if (connector) connector->SetVisible(false);
    }
    if (Target() && (!Overlay() || !Widget()) && stretch) MoveCenter(*stretch,x,y);
}

void UIReticleManager::ActivateOverlay() {
    if (!overlayTarget || !host.dispatch) return;
    MauiEvent event;
    event.type=EMauiEventType(22);
    event.x=event.y=-1;
    host.dispatch(*overlayTarget,event);
}

bool UIReticleManager::SameSelection(UserSelection& a,UserSelection& b) {
    auto ai=Live(a,a.begin()),bi=Live(b,b.begin());
    if (ai==a.end() || bi==b.end()) return ai==a.end() && bi==b.end();
    // The original compares each live entry against every entry in the
    // other set, stopping at the first mismatch. Even two identical sets
    // of multiple different units will therefore refresh the cursor.
    for (;ai!=a.end();ai=Live(a,++ai)) {
        for (auto it=bi;it!=b.end();it=Live(b,++it))
            if (ai->second.Get()!=it->second.Get()) return false;
    }
    return true;
}

bool UIReticleManager::SetTarget(UserEntity* next) {
    auto* old=Target();
    target.Set(next);
    UserSelection selection=host.world?host.world->Orders().Selected():UserSelection{};
    if (old==Target() && SameSelection(selection,previous)) return true;
    previous=selection;
    bool allowed=true;
    if (host.restrictTarget && next) {
        allowed=selection.empty() && Owner(*next)==FocusArmy();
        if (!allowed) target.Set(nullptr);
    }
    Center();
    return allowed;
}
} // namespace Moho
