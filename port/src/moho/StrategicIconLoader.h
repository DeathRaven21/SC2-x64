#pragma once

struct lua_State;
namespace Moho {
class BatchTextureCache;
enum EGenericIconType : int {
    GIT_Land,GIT_LandHL,GIT_Naval,GIT_NavalHL,GIT_Air,GIT_AirHL,GIT_Structure,GIT_StructureHL
};
void ICON_RegisterReflection();                                                  // 0x108c4a0

namespace draw {
struct StrategicIconSet;
void LoadGenericIcons(StrategicIconSet&,BatchTextureCache&,lua_State*);          // 0xa61ca0
void LoadStatusIcons(StrategicIconSet&,BatchTextureCache&,lua_State*);           // 0xa61f20
} // namespace draw
} // namespace Moho
