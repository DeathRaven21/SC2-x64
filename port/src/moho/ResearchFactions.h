#pragma once
#include "UIScene.h"
#include <set>

namespace Moho {
class UserOrderContext;
namespace ui {
struct ResearchFactions {
    int current=-1;
    std::set<int> available;
    bool dirty=false;

    bool Station(const UserOrderContext&,bool selected,std::string& faction);    // 0xbfab80
    void Collect(const UserOrderContext&);                                     // 0xbfb040
    void Groups(Scene&) const;
    Element* Logo(Scene&) const;                                              // 0xbfb350
    void Cycle(bool forward);                                                 // 0xc02010, 0xc021e0
};
} // namespace ui
} // namespace Moho
