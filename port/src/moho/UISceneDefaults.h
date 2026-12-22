#pragma once
#include "UIScene.h"
#include <utility>

namespace Moho::ui {
// The packed control constructors at 0xc04280, 0xc041d0, 0xc04220 and
// 0xc042e0 omit the tooltip and UV pointers. The HUD supplies their values
// separately. An unbound dynamic control starts with an empty tooltip and
// a full texture rectangle, as in the scene loader.
inline Element NewLabel(std::string name={}) {
    Element e;
    e.kind=Kind::Label;
    e.name=std::move(name);
    e.enabled=false;
    e.style.color=0;
    e.style.localize=true;
    return e;
}
inline Element NewImage(std::string name={}) {
    Element e;
    e.kind=Kind::Image;
    e.name=std::move(name);
    e.enabled=false;
    return e;
}
inline Element NewButton(std::string name={}) {
    Element e;
    e.kind=Kind::Button;
    e.name=std::move(name);
    return e;
}
} // namespace Moho::ui
