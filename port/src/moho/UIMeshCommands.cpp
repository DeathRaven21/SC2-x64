#include "UIConsole.h"
#include "EntityDB.h"
#include "EntityDisplay.h"
#include "EntityMesh.h"
#include "Sim.h"
#include "UserSelectionIds.h"
#include "gpg/Log.h"
#include "gpg/Str.h"

namespace Moho {
void UIConsole::SetTextureSetByName(const ConsoleArgs& args) {                 // 0xa35490
    if (!mSession || !mSession->view.session || args.size()!=2) return;
    auto* db=mSession->sim.mEntities;
    for (auto id:SelectedUnitIds(mSession->view))
        if (auto* entity=db?db->Find(id):nullptr) SetEntityTextureSet(*entity,args[1]);
}

void UIConsole::SetMeshVisible(const ConsoleArgs& args) {                      // 0xa35620
    auto& view=mSession?mSession->view:mView;
    if (!view.session || args.size()!=2) return;
    const auto value=gpg::STR_ToLower(args[1].c_str());
    if (value!="false" && value!="true") return;
    const bool visible=value=="true";
    gpg::LOG_Printf("Setting mesh visibile flag on selected units to %s",visible?"TRUE":"FALSE");
    auto* db=mSession?mSession->sim.mEntities:nullptr;
    for (auto id:SelectedUnitIds(view))
        if (auto* entity=db?db->Find(id):nullptr) SetEntityDisplayFlag(*entity,visible);
}
} // namespace Moho
