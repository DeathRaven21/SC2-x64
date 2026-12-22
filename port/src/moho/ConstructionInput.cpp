#include "ConstructionInput.h"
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
        click();
    }
    return true;
}
} // namespace Moho::ui
