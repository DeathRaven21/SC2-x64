#include "ConstructionController.h"
#include "UISceneButton.h"
#include "MauiEvent.h"
#include "UserEntityIndex.h"
#include "UnitBlueprint.h"
#include "UserCommandMode.h"
#include "UserSelectionInsert.h"
#include <algorithm>
extern "C" {
#include <lua.h>
}

namespace Moho::ui::construction {
namespace {
using Kind=ConstructionBar::Kind;
using Units=UserOrderContext::Units;
using Action=ConstructionBar::Action;

bool Production(const UserCommand& command) {
    auto type=command.Type();
    return type==UNITCOMMAND_BuildFactory || type==UNITCOMMAND_BuildMobile;
}

bool AcceptsModule(const UserUnit& unit,const RUnitBlueprint& bp,const RRuleGameRules* rules) {
    if (!CanUpgrade(unit,bp.mBlueprintId)) return false;
    if (unit.mQueue) for (auto& entry:unit.mQueue->Commands()) {
        auto* cmd=entry.Get();
        if (cmd && cmd->mConstant.mBlueprint==&bp) return false;
    }
    return !unit.mDead && unit.HasCategory(rules,"FACTORY");
}

// 0xbdb680. The icon stores the last order ID in the displayed group.
// Only the right mouse button can spill into earlier matching orders.
bool EditQueue(UserOrderContext& client,UserUnit& unit,int id,Press press) {
    auto* queue=unit.mAlternateQueue ? unit.mAlternateQueue.get() : unit.mQueue.get();
    if (!queue) return false;
    auto& list=queue->Commands();
    int remaining=press.Quantity();
    const RBlueprint* previous=nullptr;
    bool changed=false;
    for (auto i=list.size();i;--i) {
        auto* cmd=list[i-1].Get();
        if (!cmd) continue;
        auto* bp=cmd->mConstant.mBlueprint;
        if (!press.right) {
            if (cmd->mConstant.mId!=id) continue;
            auto* type=bp ? bp->AsUnit() : nullptr;
            if (type && Category(*type,"UPGRADEMODULE")) break;
            if (Production(*cmd)) {
                client.IncreaseCount(*cmd,remaining);
                changed=true;
            }
            continue;
        }
        if (!changed && cmd->mConstant.mId!=id) continue;
        if (previous && previous!=bp) break;
        if (!Production(*cmd)) continue;
        const int count=cmd->Count();
        const bool spill=int(unsigned(count)-unsigned(remaining))<0;
        if (spill) {
            remaining=int(unsigned(remaining)-unsigned(count));
            previous=bp;
        }
        // The original also sends a zero delta for an already drained row.
        client.DecreaseCount(*cmd,spill ? count : remaining);
        changed=true;
        if (!spill) break;
    }
    return changed;
}

void ModuleFeedback(ConstructionController* owner,const BuildFeedback& view,Element* item,
                    const RUnitBlueprint& bp) {
    if (view.hideTip) view.hideTip();
    if (!item) return;
    auto index=std::to_string(unsigned(item->selectionIndex)+1);
    Scene* scene=owner?owner->scene:view.scene;
    if (scene) {
        if (auto* box=scene->Find(("addon_checkbox_"+index).c_str())) box->SetVisible(true);
        if (auto* mark=scene->Find(("addon_checkmark_"+index).c_str()))
            mark->style.image.SetTexture(*mark,view.device,
                "/textures/ui/common/pc/frontend/common/checkmark_on_gray_u.dds",view.textures);
    }
    if (item->kind==ui::Kind::Button) {
        item->enabled=false;
        if (view.refresh) view.refresh(*item);
        else {
            SceneButton button;
            button.device=view.device;
            button.textures=view.textures;
            button.Refresh(*item);
        }
    } else {
        std::string directory=owner?owner->iconDirectory:"/textures/ui/common/icons/hud/pc_units";
        auto path=directory+"/"+bp.mBlueprintId+"_d.dds";
        item->style.image.SetTexture(*item,view.device,path.c_str(),view.textures);
    }
}

Result Build(UserOrderContext& client,const Units& units,UserUnit& current,RUnitBlueprint& bp,
             Element* item,int quantity,const BuildFeedback& view,ConstructionController* owner) {
    const bool module=Category(bp,"UPGRADEMODULE");
    const bool stationary=bp.mPhysics.mMotionType==RULEUMT_None || Category(bp,"NEEDMOBILEBUILD");
    Result result=Result::Ignored;
    if (stationary && !module) {
        auto* L=client.view.lua;
        if (!L) return Result::Ignored;
        // StartCommandMode performs its own cancellation in the game script.
        lua_createtable(L,0,1);
        lua_pushstring(L,bp.mBlueprintId.c_str());
        lua_setfield(L,-2,"name");
        UserCommandMode mode{"build",LuaObject(L,-1)};
        lua_pop(L,1);
        StartUserCommandMode(L,mode);
        if (owner && owner->host.controller) owner->Activate(false);
        result=Result::Placement;
    } else {
        // Collect the complete set before any callback can change a queue.
        // Weak entries allow the preceding order to retire another unit.
        UserSelection accepted;
        for (auto* unit:units)
            if (!stationary || AcceptsModule(*unit,bp,client.rules)) InsertUserSelection(accepted,unit,unit);
        auto* builder=current.mBlueprint?current.mBlueprint->AsUnit():nullptr;
        SUnitCommand order(UNITCOMMAND_BuildFactory);
        order.mBlueprint=&bp;
        if (!stationary)
            order.mUnknown70=order.mUnknown74=module || (builder && builder->mBuild.mBuildSingle)?
                                               1:quantity;
        UserEntityIndex::Visit(accepted,[&](UserEntity& entity) {
            client.Issue(Units{entity.ToUserUnit()},order,false,false);
            result=Result::Changed;
        });
        if (stationary) ModuleFeedback(owner,view,item,bp);
    }
    if (view.sound) view.sound("SC2/SC2/Interface/HUD/snd_UI_HUD_Generic_Click");
    return result;
}
} // namespace

void SetQueueFlag(UserOrderContext& client,UserUnit& unit,Kind kind,bool enabled) {
    bool repeat=kind==Kind::RepeatQueue;
    auto& flag=repeat?unit.mFlag220:unit.mFlag221;
    if (flag==enabled) return;
    client.driver.UnitCommand(unit.mId,repeat?"SetRepeatQueue":"SetPaused",enabled?"true":"false");
    flag=enabled;
}

Result Activate(ConstructionBar& bar,const Action& a,UserOrderContext& client,Press press) {
    return Activate(bar,a,client,press,{});
}

Result Activate(ConstructionBar& bar,const Action& a,UserOrderContext& client,Press press,
                const BuildFeedback& view) {
    if (a.kind==Kind::None) return Result::Ignored;
    Units units;
    UserUnit* selected=nullptr;
    for (auto& entry:client.Selected()) {
        auto* unit=dynamic_cast<UserUnit*>(entry.second.Get());
        if (!unit || unit->mDead || ((unit->mId.value>>20)&255u)!=client.view.army ||
            !Eligible(*unit,client.rules,client.view.army)) continue;
        if (unit->mId.value==bar.BuilderId()) selected=unit;
        units.push_back(unit);
    }
    if (!selected) return Result::Ignored;
    if (a.kind==Kind::ContextQueueAction)
        return EditQueue(client,*selected,a.commandId,press) ? Result::Changed : Result::Ignored;
    if (press.right) return Result::Ignored;
    switch (a.kind) {
    case Kind::ConstructionTabSelect:
        return bar.PickTab(a.index)?Result::Changed:Result::Ignored;
    case Kind::StripNavigateNext: case Kind::StripNavigatePrevious:
        return bar.Scroll(a.kind==Kind::StripNavigateNext?1:-1)?Result::Changed:Result::Ignored;
    case Kind::PauseConstruction: case Kind::RepeatQueue: {
        bool repeat=a.kind==Kind::RepeatQueue;
        auto flag=repeat?&UserUnit::mFlag220:&UserUnit::mFlag221;
        bool enabled=!std::all_of(units.begin(),units.end(),[&](UserUnit* u) {return u->*flag;});
        for (auto* u:units) SetQueueFlag(client,*u,a.kind,enabled);
        return Result::Changed;
    }
    case Kind::ConstructUnit: {
        if (!a.blueprint) break;
        auto options=Options(client,units.front());
        if (std::find(options.begin(),options.end(),a.blueprint)==options.end()) break;
        UserSelection builders;
        for (auto* unit:units) InsertUserSelection(builders,unit,unit);
        client.SetBuilders(builders);                                         // 0xbdacc7
        auto* item=view.scene?view.scene->Find(("buildbar_slot"+std::to_string(a.index)).c_str()):nullptr;
        return Build(client,units,*units.front(),*a.blueprint,item,press.Quantity(),view,nullptr);
    }
    default: break;
    }
    return Result::Ignored;
}
} // namespace Moho::ui::construction

namespace Moho::ui {
bool ConstructionController::ContextQueue(UserOrderContext& client,const Element& button,
                                          const MauiEvent& event) {
    if (!scene || (event.keyCode!=1 && event.keyCode!=3)) return true;
    auto name="buildqueue_uniticon"+std::to_string(unsigned(button.selectionIndex)+1);
    if (auto* icon=scene->Find(name.c_str())) {
        if (auto* unit=CurrentBuilder(client))
            construction::EditQueue(client,*unit,icon->userData,
                {event.keyCode==3,bool(event.modifiers&1),bool(event.modifiers&2)});
    }
    return true;
}

construction::Result ConstructionController::BuildSlot(UserOrderContext& client,UserSelection& group,
    RUnitBlueprint* bp,int quantity,const BuildSlots& slots,const construction::BuildFeedback& view) {
    if (scene) for (unsigned i=0;i<slots.size();++i) {
        auto* item=scene->Find(("buildbar_slot"+std::to_string(i+1)).c_str());
        if (item && slots[i].blueprint==bp) return Construct(client,group,bp,item,quantity,view);
    }
    return construction::Result::Ignored;
}

construction::Result ConstructionController::Construct(UserOrderContext& client,UserSelection& group,
    RUnitBlueprint* bp,Element* item,int quantity,const construction::BuildFeedback& view) {
    UserOrderContext::Units units;
    UserEntityIndex::Visit(group,[&](UserEntity& entity) {
        if (auto* unit=entity.ToUserUnit()) units.push_back(unit);
    });
    if (units.empty() || !bp || !item) return construction::Result::Ignored;
    auto* current=CurrentBuilder(client);
    if (!current) return construction::Result::Ignored;
    return construction::Build(client,units,*current,*bp,item,quantity,view,this);
}
} // namespace Moho::ui
