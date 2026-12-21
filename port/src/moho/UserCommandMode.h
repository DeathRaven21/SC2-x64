#pragma once
#include "UserOrder.h"
#include <string>

namespace Moho {
struct UserCommandMode {
    std::string name;
    LuaObject data;
};

bool GetUserOption(lua_State*,const char* key);                                // 0xac7200
UserCommandMode GetUserCommandMode(lua_State*);                                 // 0xa3c5a0
void StartUserCommandMode(lua_State*,const UserCommandMode&);                   // 0xa3c820

// Callbacks run on the user VM. The simulation VM may own the command's
// Lua payload, so constructing an event copies it across states.
LuaObject UserCommandEvent(UserOrderContext&,const UserOrderContext::Units&,
                           const SUnitCommand&,bool clear);                    // 0xa3cb00
void OnUserCommandIssued(UserOrderContext&,const UserOrderContext::Units&,
                         const SUnitCommand&,bool clear);                      // 0xa3d350
void StartUserCursorText(lua_State*,float x,float y,const char* text,unsigned color,
                         float duration,bool centered);                       // 0xa3dbe0
void StopUserCursorText(lua_State*);                                          // 0xa3dd70
void EndUserCommandMode(lua_State*);                                          // 0xa3c9b0
LuaObject VerifyScriptCommand(UserOrderContext&,const UserOrderContext::Units&,
                              const SUnitCommand&,bool clear);                 // 0xa3d150
LuaObject VerifyScriptCommand(UserOrderContext&,const UserSelection&,
                              const SUnitCommand&,bool clear);                 // 0xa3d000
} // namespace Moho
