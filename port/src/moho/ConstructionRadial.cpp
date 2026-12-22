#include "ConstructionController.h"
#include "UISceneButton.h"
#include "UISceneRadial.h"
#include "UISceneTicks.h"
#include "UnitBlueprint.h"
#include "UserOrder.h"
#include <iterator>
#include <set>

namespace Moho::ui {
ConstructionController::Presentation ConstructionController::RadialPresentation(
    UserOrderContext& client,const RadialView& view) {
    Presentation callbacks;
    callbacks.radial=[this,&client,view](UserUnit* unit,unsigned index) {
        return ShowRadial(client,unit,index,view);
    };
    callbacks.cycle=[this,&client,view](unsigned previous,UserUnit* unit) {
        CycleRadial(client,previous!=0,unit,view);
    };
    return callbacks;
}

bool ConstructionController::ShowRadial(UserOrderContext& client,UserUnit* unit,unsigned index,
                                         const RadialView& view) {
    if (!unit) return false;
    if (!construction::InFocusArmy(*unit,client)) return false;
    Activate(true);
    page=index;
    selected.Set(unit);
    const auto choices=construction::Options(client,unit);

    auto find=[&](const std::string& key) {
        return scene?scene->Find(key.c_str()):nullptr;
    };
    std::array<Element*,8> slots{};
    for (unsigned i=0;i<slots.size();++i) {
        auto* item=slots[i]=find("item_"+std::to_string(i+1));
        if (item) item->style.image.SetTexture(*item,view.device,nullptr,view.textures);
    }
    radialItems.fill(nullptr);
    auto label=[&](const char* key,const char* value) {
        if (auto* e=find(key)) {
            if (view.updates.label) view.updates.label(*e,value);
            else e->style.text=value;
        }
    };
    label("label_unit_name","");
    label("label_mass_cost","---");
    label("label_energy_cost","---");
    label("label_time_cost","---");
    label("label_unit_descript","");
    if (auto* info=find("infopane_main")) info->SetVisible(false);

    bool filled=false;
    auto place=[&](unsigned i,RUnitBlueprint* bp,bool disabled) {
        auto* item=slots[i];
        auto path=iconDirectory+"/"+bp->mBlueprintId+(disabled?"_d.dds":".dds");
        item->style.image.SetTexture(*item,view.device,path.c_str(),view.textures);
        radialItems[i]=bp;
        filled=true;
    };
    construction::Choices unassigned;
    for (auto* bp:choices) {
        auto number=bp->mGeneral.mBuildIconIndex;
        if (!number || number>slots.size()) {
            unassigned.push_back(bp);
            continue;
        }
        if (bp->mGeneral.mBuildIconPage!=page || !slots[number-1]) continue;
        bool disabled=construction::Category(*bp,"UPGRADEMODULE") &&
                      !construction::CanUpgrade(*unit,bp->mBlueprintId);
        place(number-1,bp,disabled);
    }
    // Unnumbered choices are repeated on every page, with the disabled
    // artwork. The original exhausts numbered choices before filling holes.
    unsigned next=0;
    for (auto* bp:unassigned) {
        while (next<slots.size() && (!slots[next] || radialItems[next])) ++next;
        if (next==slots.size()) break;
        place(next++,bp,true);
    }
    if (view.updates.queue) view.updates.queue();
    if (view.updates.builderStrip) view.updates.builderStrip();
    else if (view.updates.world) ShowBuilders(client,*view.updates.world,view.device,view.textures);
    if (auto* group=find("construction_item_radial")) {
        SceneTicks local;
        auto& ticks=view.ticks?*view.ticks:local;
        auto& wheel=group->style.widget.Radial();
        wheel.Reapply(*group,scene,ticks);
        wheel.Highlight(*group,scene,ticks);
    }
    return filled;
}

// 0xbd2470. The menu lists signed page numbers in order, but the
// highlight and three auxiliary buttons use one-based list positions.
void ConstructionController::CycleRadial(UserOrderContext& client,bool previous,UserUnit* unit,
                                         const RadialView& view) {
    if (!unit) unit=CurrentBuilder(client);
    if (!unit || !scene) return;
    if (auto* group=scene->Find("g_pause_repeat"))
        group->SetVisible(!unit->HasCategory(client.rules,"ENGINEER"));

    std::set<int> pages;
    for (auto* bp:construction::Options(client,unit)) pages.insert(int(bp->mGeneral.mBuildIconPage));
    if (pages.empty()) return;
    const auto initial=page;
    // An incomplete scene can be missing every item. Stop after one full
    // traversal even when the initial page is absent from the new set.
    for (std::size_t tries=0;tries<pages.size();++tries) {
        auto pos=pages.find(int(page));
        if (pos==pages.end()) pos=pages.begin();
        else if (previous) {
            if (pos==pages.begin()) pos=pages.end();
            --pos;
        } else if (++pos==pages.end()) pos=pages.begin();
        if (ShowRadial(client,unit,unsigned(*pos),view) || page==initial) break;
    }

    auto* highlights=scene->Find("g_additional_y");
    auto* buttons=scene->Find("g_additional_buttons");
    if (!highlights || !buttons) return;
    for (auto* item:highlights->children) item->SetVisible(false);
    for (auto* item:buttons->children) {
        auto& button=*static_cast<Element*>(item);
        SetButtonState(button,0,view.refresh);
        button.enabled=true;
        if (view.refresh) view.refresh(button);
    }
    auto index=std::distance(pages.begin(),pages.find(int(page)))+1;
    for (unsigned i=unsigned(pages.size())+1;i<=3;++i) {
        if (auto* button=scene->Find(("add_0"+std::to_string(i)).c_str())) {
            button->enabled=false;
            if (view.refresh) view.refresh(*button);
        }
    }
    auto suffix=std::to_string(index);
    if (auto* marker=scene->Find(("add_y_0"+suffix).c_str())) marker->SetVisible(true);
    if (auto* current=scene->Find(("add_0"+suffix).c_str())) SetButtonState(*current,1,view.refresh);
}
} // namespace Moho::ui
