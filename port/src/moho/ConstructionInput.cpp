#include "ConstructionInput.h"
#include "UISceneRadial.h"
#include "UISceneTicks.h"
#include "UnitBlueprint.h"
#include "UserSelectionInsert.h"
#include <algorithm>

namespace Moho::ui {
namespace {
void CancelBuild(UserOrderContext& client,UserUnit& builder,const RUnitBlueprint& product,int amount) {
    auto* queue=builder.mAlternateQueue ? builder.mAlternateQueue.get() : builder.mQueue.get();
    if (!queue) return;
    // X cancels orders for this product even across unrelated groups.
    // The PC queue icon uses the narrower contiguous group at 0xbdb680.
    auto& list=queue->Commands();
    for (auto i=list.size();i && amount;--i) {
        auto* cmd=list[i-1].Get();
        if (!cmd || cmd->mConstant.mBlueprint!=&product) continue;
        if (cmd->Type()!=UNITCOMMAND_BuildFactory && cmd->Type()!=UNITCOMMAND_BuildMobile) continue;
        int delta=std::min(amount,cmd->Count());
        if (!delta) continue;
        client.DecreaseCount(*cmd,delta);
        amount=int(unsigned(amount)-unsigned(delta));
    }
}
} // namespace

bool ConstructionInput::Build(Element& item,RUnitBlueprint* bp,const MauiEvent& event) {
    if (event.keyCode==3) return false;
    auto* builder=panel.CurrentBuilder(client);
    if (!builder) return false;
    auto click=[&] {
        if (feedback.sound) feedback.sound(panel.host.controller ?
            "SC2/SC2/Interface/XBOX360/Construction/snd_UI_360_Construction_Select" :
            "SC2/SC2/Interface/HUD/snd_UI_HUD_Generic_Click");
    };
    if (panel.tab==ConstructionTab::Storage) {
        if (services && bp && builder->HasCategory(client.rules,"TRANSPORTATION")) {
            auto found=panel.cargo.find(bp->mBlueprintId);
            if (found!=panel.cargo.end()) {
                const auto& cargo=found->second;
                construction::ToggleCargo(client,*services,*builder,{bp,cargo.count,cargo.passengers});
            }
            if (presentation.strip) presentation.strip(panel.CurrentBuilder(client));
        }
        click();
        return false;
    }
    if (!bp) return false;
    if (event.type==MET_ButtonPress || event.button==EMJB_A) {
        UserSelection group;
        if (event.button==EMJB_A) InsertUserSelection(group,builder,builder);
        else group=panel.RefreshBuilders(client);
        client.SetBuilders(group);
        int amount=(event.modifiers&0x201) ? 5 : (event.modifiers&2) ? 25 : 1;
        panel.Construct(client,group,bp,&item,amount,feedback);
    } else {
        if (event.button==EMJB_X)
            CancelBuild(client,*builder,*bp,(event.modifiers&0x200) ? 5 : 1);
        if (radial.updates.queue) radial.updates.queue();
        else RefreshQueue();
        click();
    }
    return true;
}

void ConstructionInput::Update() {
    auto updates=radial.updates;
    if (!updates.queue) updates.queue=[this] { RefreshQueue(); };
    panel.Update(client,updates);
}

bool ConstructionInput::Button(const MauiEvent& event) {
    if (event.type!=MET_JoystickButtonRelease) return false;
    switch (event.button) {
    case EMJB_B:
        panel.Activate(false);
        return true;
    case EMJB_Y: {
        auto view=radial;
        if (!view.updates.queue) view.updates.queue=[this] { RefreshQueue(); };
        panel.CycleRadial(client,false,nullptr,view);
        if (auto* group=panel.scene?panel.scene->Find("construction_item_radial"):nullptr) {
            SceneTicks local;
            auto& ticks=radial.ticks?*radial.ticks:local;
            auto& wheel=group->style.widget.Radial();
            wheel.Reapply(*group,panel.scene,ticks);
            wheel.Highlight(*group,panel.scene,ticks);
        }
        return true;
    }
    case EMJB_LeftShoulder:
    case EMJB_RightShoulder:
        if (auto* world=radial.updates.world) {
            auto wheel=radial;
            if (!wheel.updates.queue) wheel.updates.queue=[this] { RefreshQueue(); };
            auto view=presentation.radial ? presentation : panel.RadialPresentation(client,wheel);
            panel.CycleBuilder(client,*world,event.button==EMJB_LeftShoulder,view,camera);
        }
        break;
    case EMJB_DPadUp: panel.ToggleRepeat(client);break;
    case EMJB_DPadDown: panel.TogglePause(client);break;
    case EMJB_Start: if (start) start();break;
    default: break;
    }
    // Only B and Y consume the release, including when a shoulder button
    // successfully focused another factory.
    return false;
}

bool ConstructionInput::Dispatch(ConstructionAction action,Element& item,const MauiEvent& event) {
    using A=ConstructionAction;
    switch (action) {
    case A::Button: return Button(event);
    case A::Analog: return false;                                                // 0xbda950
    case A::Previous: panel.PreviousStrip(client,presentation);return true;      // 0xbdb5a0
    case A::Next: panel.NextStrip(client,presentation);return true;              // 0xbdb610
    case A::Build:
        for (const auto& slot:panel.bar.Slots())
            if (slot.control==&item) return Build(item,slot.blueprint,event);
        if (panel.scene) for (unsigned i=0;i<panel.radialItems.size();++i)
            if (panel.scene->Find(("item_"+std::to_string(i+1)).c_str())==&item)
                return Build(item,panel.radialItems[i],event);
        return false;
    case A::Select: return Select(item);
    case A::Deselect: return Deselect();
    case A::ShowTip:
        if (showTip) showTip(item);
        return true;
    case A::HideTip:
        hovered=nullptr;
        if (feedback.hideTip) feedback.hideTip();
        return true;
    case A::Queue: return panel.ContextQueue(client,item,event);
    case A::Repeat:                                                             // 0xbdbea0
        if (event.keyCode==1) panel.ToggleRepeat(client);
        return true;
    case A::Pause:                                                              // 0xbdbf10
        if (event.keyCode==1) panel.TogglePause(client);
        return true;
    case A::Tab:                                                                // 0xbdbf80
        panel.SelectTab(client,ConstructionTab(item.userData),presentation,feedback.device,feedback.textures);
        return true;
    default: return false;
    }
}
} // namespace Moho::ui
