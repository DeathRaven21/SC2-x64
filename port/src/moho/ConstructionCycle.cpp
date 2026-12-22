#include "ConstructionController.h"
#include "CameraImpl.h"
#include "CameraList.h"
#include "SpatialTree.h"
#include "UnitBlueprint.h"
#include "UserOrder.h"
#include "UserEntityIndex.h"
#include <algorithm>

namespace Moho::ui {
ConstructionController::BuilderList ConstructionController::GatherBuilders(UserOrderContext& client,
                                                                             const SpatialTree& world) const {
    gpg::fastvector_n<void*,100> entries;
    world.Query(0x100,entries);
    BuilderList available;
    for (auto* entry:entries) {
        auto* entity=static_cast<UserEntity*>(entry);
        if (!entity || !construction::InFocusArmy(*entity,client)) continue;
        auto* unit=entity->ToUserUnit();
        if (unit && construction::Eligible(*unit,client,host.controller))
            available.InsertRange(available.end(),&unit,&unit+1);
    }
    return available;
}

ConstructionController::BuilderList ConstructionController::BuilderOrder(UserOrderContext& client,
                                                                          const SpatialTree& world) {
    auto available=GatherBuilders(client,world);
    BuilderList ordered;
    // Anchor the strip on the current builder. A stale selection not found
    // in the spatial query must result in an empty strip.
    for (auto i=available.begin();i!=available.end();++i) {
        if (*i!=CurrentBuilder(client)) continue;
        ordered.InsertRange(ordered.end(),i,available.end());
        if (i!=available.begin()) ordered.InsertRange(ordered.end(),available.begin(),i);
    }
    return ordered;
}

void ConstructionController::ShowBuilders(UserOrderContext& client,const SpatialTree& world,
                                          ID3DDeviceResources* device,SceneTextures* textures) {
    if (!host.controller) return;
    auto units=BuilderOrder(client,world);
    for (auto& slot:slots) {
        if (slot.background) slot.background->style.opacity=1.f;
        if (slot.idle) slot.idle->SetVisible(false);
        if (slot.icon) slot.icon->SetVisible(false);
    }
    const auto n=units.size();
    if (n<2) return;
    const auto first=n>=5?0u:n>=3?1u:2u;
    const auto last=first+std::min(slots.size(),n);
    for (unsigned i=0;i<slots.size();++i)
        if ((i<first || i>=last) && slots[i].background) slots[i].background->style.opacity=.4f;

    auto show=[&] {
        for (auto i=first;i<last;++i)
            if (slots[i].icon) slots[i].icon->SetVisible(true);
    };
    // The two-builder branch exposes the icons before changing textures.
    if (n==2) show();
    for (auto i=first;i<last;++i) {
        auto* unit=units[(n+i-2)%n];
        if (auto* icon=slots[i].icon) {
            auto* bp=unit->mBlueprint;
            if (!bp) continue;
            auto path=iconDirectory+"/"+bp->mBlueprintId+".dds";
            icon->style.image.SetTexture(*icon,device,path.c_str(),textures);
        }
    }
    if (n!=2) show();
    for (auto i=first;i<last;++i)
        if (auto* idle=slots[i].idle) idle->SetVisible(units[(n+i-2)%n]->IsQueueIdle());
}

void ConstructionController::CycleBuilder(UserOrderContext& client,const SpatialTree& world,bool previous,
                                          const Presentation& view,WorldCamera* camera) {
    if (!host.controller) return;
    auto units=BuilderOrder(client,world);
    if (units.size()<=1) return;
    if (!camera) camera=CameraList::Get().Find("WorldCamera");
    auto* target=units[previous?units.size()-1:1];
    UserSelection group;
    InsertUserSelection(group,target,target);
    if (camera) camera->FocusSelection(group,false,camera->Distance(),0.f);
    client.Select(group,true);
    Present(client,target,view);
}
} // namespace Moho::ui
