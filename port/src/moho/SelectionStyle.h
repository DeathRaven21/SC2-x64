#pragma once
#include "SelectionBrackets.h"
#include <string>

struct lua_State;
namespace Moho::draw {
struct SelectionStyle {
    RenderSelectParams params;
    std::string technique="TAlphaBlendLinearSample";
    bool Load(lua_State*);                                                      // 0xa06a30
};
} // namespace Moho::draw