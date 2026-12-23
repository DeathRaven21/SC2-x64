#include "ConstructionInput.h"
#include "ArmyVariableData.h"
#include "UIStatusBar.h"
#include "UISceneButton.h"
#include "UISceneRadial.h"
#include "UnitBlueprint.h"

namespace Moho::ui {
namespace {
void Progress(Element& bar,float value) {
    UIStatusBar state;
    state.SetValue(value);
    bar.style.fill=state.fill;
}
} // namespace

// 0xbd6c40, controller path. Each radial cell totals its own blueprint
// across the entire queue. Only the very first command drives progress.
void ConstructionInput::RefreshQueue() {
    if (!panel.scene || !panel.host.controller) return;
    auto* unit=panel.CurrentBuilder(client);
    if (!unit || unit->HasCategory(client.rules,"ESCAPEPOD")) return;
    auto& scene=*panel.scene;
    auto focus=unsigned(client.view.army);
    auto* army=focus<client.armies.size()?client.armies[focus]:nullptr;
    auto stored=army?army->mEconomy.mValues[0]:SEconValue{};
    auto* button=scene.Find("x_button");
    auto* caption=scene.Find("label_x_button");
    auto toggle=[&](bool state) {
        if (!button || !caption) return;
        button->style.opacity=state ? 1.f : .5f;
        button->enabled=state;
        if (radial.refresh) radial.refresh(*button);
        else {
            SceneButton control;
            control.device=radial.device;
            control.textures=radial.textures;
            control.Refresh(*button);
        }
        const char* key=state ? "label_enabled_white" : "label_disabled_white";
        caption->style.color=color ? color(key) : (state ? 0xffffffffu : 0xff808080u);
    };
    toggle(false);
    auto item=[&](unsigned i) { return scene.Find(("item_"+std::to_string(i+1)).c_str()); };
    auto label=[&](Element& e,const std::string& value) {
        if (radial.updates.label) radial.updates.label(e,value);
        else e.style.text=value;
    };
    for (unsigned i=0;i<panel.radialItems.size();++i) {
        auto suffix=std::to_string(i+1);
        auto* count=scene.Find(("label_queue_"+suffix).c_str());
        auto* icon=item(i);
        auto* bar=scene.Find(("status_build_"+suffix).c_str());
        if (!count || !icon || !bar) continue;
        Progress(*bar,0);
        label(*count,"");
        auto* bp=panel.radialItems[i];
        if (!bp) continue;
        RUnitBlueprint* selected=nullptr;
        if (auto* group=scene.Find("construction_item_radial"))
            if (auto* chosen=group->style.widget.Radial().Current(*group)) {
                for (unsigned j=0;j<panel.radialItems.size();++j)
                    if (chosen==item(j)) selected=panel.radialItems[j];
            }
        unsigned quantity=0;
        auto* queue=unit->mAlternateQueue ? unit->mAlternateQueue.get() : unit->mQueue.get();
        if (queue) {
            auto& list=queue->Commands();
            for (auto& link:list) {
                auto* cmd=link.Get();
                if (!cmd || cmd->mConstant.mBlueprint!=bp) continue;
                if (cmd->Type()!=UNITCOMMAND_BuildFactory && cmd->Type()!=UNITCOMMAND_BuildMobile) continue;
                quantity+=unsigned(cmd->Count());
                if (&link==&list[0]) Progress(*bar,unit->mUnitVariable.mUnknown2C[3]);
                if (selected==bp) toggle(true);
            }
        }
        if (quantity) label(*count,std::to_string(int(quantity)));
        if (!army) continue;
        const auto& v=unit->mUnitVariable.mAttributes.mValues;
        bool enough=stored.mMass>=v[22]*bp->mEconomy.mMassValue &&
                    stored.mEnergy>=v[21]*bp->mEconomy.mEnergyValue;
        icon->style.color=enough ? 0xffffffffu : (color?color("build_need_resources"):0xffff0000u);
        RefreshCosts();
    }
}
} // namespace Moho::ui
