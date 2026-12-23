#include "HudButtons.h"
#include "ConstructionInput.h"
#include "GameSessionManager.h"
#include "ResearchScene.h"

namespace Moho::ui {
void HudButtons::BindResearch(ResearchScene& scene,UserOrderContext& orders) {
    station=[&](bool selected) {
        return scene.factions.Station(orders,selected,scene.tabs.faction);
    };
    openResearch=[&] { scene.Open(); };
}

bool HudButtons::Handle(const MauiEvent& event) const {
    if (event.type!=MET_JoystickButtonRelease || hud.blocked) return false;
    switch (event.button) {
    case EMJB_Start:
        if (menu) menu(true);
        return false;
    case EMJB_Back:
        if (current && current()) {
            auto* manager=current();
            if (manager && !manager->IsCampaign()) {
                if (toggleScoreboard) toggleScoreboard();
                return false;
            }
        }
        objectives.Activate(!objectives.requested);
        return false;
    case EMJB_Y:
        break;
    default:
        return false;
    }

    // Cursor priority is builder, then research station. Only the
    // construction path consumes the release, even when research opens.
    bool build=construction && construction->panel.Available(construction->client,false);
    if (!build && station && station(false)) {
        if (openResearch) openResearch();
        return false;
    }
    if (construction) {
        auto& input=*construction;
        if (!build) {
            input.panel.RefreshBuilders(input.client);
            build=input.panel.builders.size()==1;
        }
        if (build) {
            input.panel.Present(input.client,nullptr,input.presentation);
            return true;
        }
    }
    if (station && station(true) && openResearch) openResearch();
    return false;
}
} // namespace Moho::ui
