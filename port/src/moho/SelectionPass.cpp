#include "SelectionPass.h"
#include "SceneRender.h"
#include "UserOrder.h"
#include "UserResearch.h"
#include "UserWorldInput.h"

namespace Moho::draw {
namespace {
constexpr char player[]="/textures/ui/common/game/selection/selection_brackets_player.dds";
constexpr char highlightedPlayer[]="/textures/ui/common/game/selection/selection_brackets_player_highlighted.dds";
constexpr char enemy[]="/textures/ui/common/game/selection/selection_brackets_enemy.dds";
constexpr char neutral[]="/textures/ui/common/game/selection/selection_brackets_neutral.dds";

const char* HighlightTexture(const UserEntity& entity,const UserOrderContext& orders) { // 0xa07ef0
    auto* focus=orders.player ? orders.player->Army(orders.view.army) : nullptr;
    unsigned index=(entity.mId.value>>20)&255;
    auto* owner=orders.player && index!=255 ? orders.player->Army(index) : nullptr;
    switch (focus ? focus->AllianceTo(owner) : ALLIANCE_Neutral) {
    case ALLIANCE_Ally: return highlightedPlayer;
    case ALLIANCE_Enemy:
        if (auto* unit=dynamic_cast<const UserUnit*>(&entity))
            if (!(unit->mFlags698&0x10)) return nullptr;
        return enemy;
    default: return neutral;
    }
}

bool Has(const SelectionPass::Set& set,const UserEntity* entity) {
    if (!entity) return false;
    // Selection slots follow traversal order and can differ from unit IDs.
    for (const auto& entry:set)
        if (entry.second.Get()==entity) return true;
    return false;
}
} // namespace

const UserSelection& SelectionPass::Additional(const UserOrderContext& orders) const {
    auto* world=orders.view.world;
    auto* drag=world ? world->SelectionDrag() : nullptr;
    return drag ? drag->Highlights() : additional;
}

void SelectionPass::AddAdditional(UserEntity* entity) {
    additional.try_emplace(entity,entity);
}

void SelectionPass::DrawConfigured(SelectionTarget& batch,const Camera& camera,
                                   const UserOrderContext& orders,float fraction,float seconds) {
    enabled=SceneRenderSettings::selectBrackets;
    style=SceneRenderSettings::selection;
    Draw(batch,camera,orders,fraction,seconds);
}

void SelectionPass::Draw(SelectionTarget& batch,const Camera& camera,
                         const UserOrderContext& orders,float fraction,float seconds) {
    if (!enabled) return;
    batch.View(camera);
    auto select=[&] { batch.Select(style.technique.c_str()); };
    auto load=[&](const UserEntity& entity) {
        auto* file=HighlightTexture(entity,orders);
        return file && batch.Load(file);
    };
    auto emit=[&](const auto& group,bool highlight) {
        for (const auto& [id,link]:group) {
            if (auto* entity=link.Get()) {
                if (highlight) {
                    if (!load(*entity)) continue;
                    batch.Bind();
                }
                batch.Emit(*entity,fraction,1);
            }
        }
    };
    const auto& selected=orders.view.selected;
    const auto& extra=Additional(orders);
    if (!selected.empty() || !extra.empty()) {
        // 0xa0804d binds even a missing player texture. Only the
        // per-entity highlight paths branch on an empty reference.
        batch.Load(player);
        select();
        batch.Bind();
        emit(selected,false);
        emit(extra,false);
        batch.Flush();
    }
    if (!orders.highlighted.empty() || !highlighted.empty()) {
        select();
        if (!orders.highlighted.empty()) emit(orders.highlighted,true);
        else emit(highlighted,true);
        batch.Flush();
    }

    auto* hover=dynamic_cast<UserUnit*>(orders.cursorTarget.Get());
    if (hover && (style.params.extraHighlight || !Has(selected,hover))) {
        for (const auto& flash:flashes)
            if (flash.entity.Get()==hover) { hover=nullptr;break; }
        if (hover && hover->IsSelectable(orders.rules) && load(*hover)) {
            select();
            batch.Bind();
            batch.Emit(*hover,fraction,style.params.highlightScale);
            batch.Flush();
        }
    }

    if (flashes.empty()) return;
    select();
    for (auto it=flashes.begin();it!=flashes.end();) {
        auto& flash=*it;
        auto* entity=flash.entity.Get();
        // The comparison precedes the increment and a long frame toggles
        // only once. Timers at exactly the boundary stay in the same phase.
        if (!entity || flash.elapsed>flash.duration) {
            it=flashes.erase(it);
            continue;
        }
        flash.elapsed+=seconds;
        flash.phase+=seconds;
        const float limit=flash.visible ? flash.onTime : flash.offTime;
        if (flash.phase>limit) {
            flash.visible=!flash.visible;
            flash.phase-=limit;
        }
        if (flash.visible && load(*entity)) {
            batch.Bind();
            batch.Emit(*entity,fraction,1);
        }
        ++it;
    }
    batch.Flush();
}
} // namespace Moho::draw
