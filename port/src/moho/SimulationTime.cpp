#include "SimulationTime.h"
#include <algorithm>
#include <cmath>
extern "C" {
#include <lua.h>
}

namespace Moho {

float GameSpeedMultiplier(int speed) {
    // 0x6129b6 multiplies the integer by a float constant before __CIpow.
    return float(std::pow(10.0,double(speed)*0.1f));
}

int GameSpeedFromMultiplier(float value) {
    // Logarithms are evaluated before the single-precision spill. The x87
    // round-and-correct sequence then floors this rounded float.
    const float level=float(10.0*std::log10(double(value)));
    // FISTP produces INT_MIN on invalid conversion. An unordered comparison
    // subtracts one from that word before the final signed clamp.
    if (std::isnan(level)) return 10;
    if (!std::isfinite(level)) return -10;
    return std::clamp(int(std::floor(level)),-10,10);
}

namespace {
int PushSecondsPerTick(lua_State* L) {                                        // 0x613260, 0x6132f0
    lua_pushnumber(L,SecondsPerTick);
    return 1;
}
} // namespace

const LuaBinding SecondsPerTickBinding{
    "SecondsPerTick","SecondsPerTick() - Return how many seconds in a tick",PushSecondsPerTick
};
} // namespace Moho
