#include "UIConsole.h"
#include "EntityBlueprint.h"
#include "EntityDB.h"
#include "Localization.h"
#include "Sim.h"
#include "Unit.h"
#include "UserMesh.h"
#include <stdexcept>
#include <utility>

namespace Moho {
UIConsole::Session::Session(UIConsole& console,Sim& simulation,SimConsoleContext& player,MeshLookup lookup)
    : owner(console),sim(simulation),view(player),lookupMesh(std::move(lookup)) {
    if (owner.mSession) throw std::logic_error("UI console already bound");
    owner.mSession=this;
}

UIConsole::Session::~Session() { owner.mSession=nullptr; }

void UIConsole::AdjustUnitScale(Sim& sim,float delta) {
    auto* session=mSession && &mSession->sim==&sim ? mSession : nullptr;
    auto& view=session ? session->view : mView;
    auto* L=view.lua;
    if (!view.session) {
        ConsolePrint("%s",LOC(L,"<LOC _No_session>").c_str());
        return;
    }
    // All three commands read the current UI selection, even though they
    // run through the simulation registry. The explicit number is a delta.
    auto& selection=view.selected;
    for (auto it=selection.begin();it!=selection.end();) {
        auto* entity=it->second.Get();
        if (!entity) {
            it=selection.erase(it);
            continue;
        }
        ++it;
        auto* mesh=session && session->lookupMesh ? session->lookupMesh(*entity) : nullptr;
        if (!mesh) continue;
        float value=mesh->Scale().x+delta;
        if (mesh->body) mesh->body->axes={value,value,value};
        mesh->scale=value;
        auto format=LOC(L,"Unit: %s set to scale: %f");
        ConsolePrint(format.c_str(),entity->mBlueprint?entity->mBlueprint->mBlueprintId.c_str():"",double(value));
        auto* object=sim.mEntities ? sim.mEntities->Find(entity->mId) : nullptr;
        auto* unit=object ? object->AsUnit() : nullptr;
        if (unit && unit->mActor) {
            auto pose=std::make_shared<CAniPose>(value,mesh->PrimaryModel());
            unit->mActor->SetPoses(pose,pose);
        }
    }
    if (selection.empty())
        ConsolePrint("%s",LOC(L,"You must have a unit selected to scale it.").c_str());
}
} // namespace Moho
