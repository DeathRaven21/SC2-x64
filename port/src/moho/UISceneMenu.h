#pragma once
#include "UIScene.h"
#include <optional>

namespace Moho::ui {
// Last control table of a .win.bdf. The parameters belong to the packed
// menu definition and do not change when a button is expanded.
struct SceneMenu {
    int mode,spacing,indent,nestedSpacing,trailing;
    explicit SceneMenu(const std::uint8_t* definition);
    static std::optional<SceneMenu> Find(const gpg::Bdf&,const Element&);
    void Initialize(Element&) const;                                          // 0xb1da40
    void Expand(Element&,Element* item) const;                                 // 0xb1da80
    void Collapse(Element& menu) const { Expand(menu,nullptr); }               // 0xb1dca0
};
} // namespace Moho::ui