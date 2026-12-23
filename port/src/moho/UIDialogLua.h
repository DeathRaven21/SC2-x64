#pragma once
#include "LuaBinder.h"
#include <functional>
#include <string>

namespace Moho {
class UIDialog;

struct UIDialogLua {
    UIDialog& dialog;
    std::function<void()> exitGame,restartGame,campaignSummary;
    std::function<void()> Response(const std::string&) const;                  // 0xc88840
    static const LuaBinding binding;
    void Register(lua_State*);
};
struct UIDialogBindings {
    UIDialogBindings(LuaInitGroups&,UIDialogLua&);
private:
    CScrLuaBinder mShow,mMessage,mHide;
};
} // namespace Moho
