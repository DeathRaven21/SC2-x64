#pragma once
#include "UserWorldCursor.h"
#include "ScriptedDecal.h"

namespace Moho {
class UserWorldInput;

// A Lua view object represents the camera currently sampling the pointer.
// Keep the referenced view, control and input state alive until destruction.
class WorldCursorLua {
public:
    WorldCursorLua(CScriptObject&,UserWorldInput&,UserWorldView&,
                   WorldOrderServices&,WorldCursorState&,UserOrderContext* orders=nullptr);
    ~WorldCursorLua();
    WorldCursorLua(const WorldCursorLua&)=delete;
    WorldCursorLua& operator=(const WorldCursorLua&)=delete;

    bool Update();
    void AttachUnit(UserUnit&) const;
    CScriptObject& widget;
    UserWorldInput& input;
    UserWorldView& view;
    WorldOrderServices& services;
    WorldCursorState& state;
    UserOrderContext* orders;
    bool hasFocusOwner=false;
    const void *focusedControl=nullptr,*commandPanel=nullptr;
    bool stretchEnemy=false;
    std::unique_ptr<ScriptedDecalLua> decals;
};
} // namespace Moho
