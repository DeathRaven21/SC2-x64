#pragma once
#include "HudCommandScene.h"
#include "MauiEvent.h"

namespace Moho::ui {
struct HudCommandInput {
    using Action=std::function<void(unsigned,const std::string&)>;
    HudCommandScene& layout;
    Action preview,activate;
    bool Button(const MauiEvent&) const;                                       // 0xbceeb0
    bool Analog(const MauiEvent&) const { return true; }                       // 0xbcf050
    static std::string Icon(const LuaObject& orders,unsigned command);          // 0xbcb5e0
};
} // namespace Moho::ui
