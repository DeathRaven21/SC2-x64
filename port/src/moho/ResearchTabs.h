#pragma once
#include "UISceneRadio.h"

namespace Moho::ui {
struct ResearchTabs {
    Scene* tree=nullptr;
    Element* background=nullptr;
    bool controller=false;
    std::string faction,category;
    SceneRadio radio;
    std::function<void()> rebuild,refreshTooltip;
    std::function<void(Element&)> refreshImage;

    const char* Faction() const { return faction.c_str(); }                    // 0xbf8080
    const char* Category() const { return category.c_str(); }                   // 0xbf80a0
    std::string Layout(const std::string* forced=nullptr) const;               // 0xc00840
    void Select(const std::string&);                                           // 0xc008f0
    void Background(const std::string&) const;                                 // 0xc011e0
    void Change(const std::string&);                                           // 0xc01530
    bool SetResearchUnitType(const std::string&);                              // 0xc02720
};
} // namespace Moho::ui
