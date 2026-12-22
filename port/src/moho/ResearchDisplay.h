#pragma once
#include "UIScene.h"
#include "UserResearchChange.h"

namespace Moho::ui {
struct ResearchDisplay final : Listener<UserResearchChange> {
    Scene* tree=nullptr;
    const LayerList* controls=nullptr;
    std::function<const UserArmy*()> focus;
    std::function<void(Element*)> refresh;
    bool pending=false;

    void Attach() { UserResearchChange::Updates().Subscribe(*this); }           // 0xbf8050
    void OnEvent(UserResearchChange) override;
    void Changed(unsigned id);                                                  // 0xc02b30
    void Points();                                                              // 0xbfe960
};
} // namespace Moho::ui
