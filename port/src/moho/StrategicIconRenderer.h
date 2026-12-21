#pragma once
#include "StrategicIconPass.h"

struct lua_State;
namespace Moho {
class PrimBatcher;
namespace draw {
// Use the same batch and texture cache as other screen-space indicators.
// The Lua tables are read at creation. The resulting state retains only
// colors and shared batch textures.
class StrategicIconRenderer {
public:
    StrategicIconRenderer(BatchTextureCache&,const LuaObject& colorEnvironment,lua_State* ui);
    bool Draw(PrimBatcher&,UserFrameReceiver&,const UserOrderContext&,
              const StrategicIconFrame&,const StrategicIconSettings& settings=defaultStrategicIcons);
    unsigned Count() const { return mCount; }
    const StrategicIconState& State() const { return mState; }
private:
    StrategicIconState mState;
    unsigned mCount=0;
};
} // namespace draw
} // namespace Moho
