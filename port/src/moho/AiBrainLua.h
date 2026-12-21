#pragma once
#include "CAiBrain.h"
#include "LuaBinder.h"
#include "SimEconomy.h"
#include <memory>
#include <ostream>
#include <vector>

namespace Moho {
class CommandLine;

class AiBrainLuaHost {
public:
    virtual ~AiBrainLuaHost()=default;
    virtual const CommandLine& Arguments() const=0;
    // The original reads the simulation associated with this Lua VM
    // (0xecd710). A single-simulation host can use the attached brain.
    virtual Sim* Simulation(lua_State*,CAiBrain& brain) const { return brain.mSim; }
    // The host supplies a writable text stream for the resolved debug
    // output, or null if unavailable. No implicit disk writes.
    virtual std::unique_ptr<std::ostream> OpenNeuralOutput(const std::string&) { return {}; }
};

LuaMetatableFactory& AiBrainMethods();                                        // 0x1577cec

// The host outlives all installed closures. The forms themselves are
// needed only during documentation or registration on a Lua state.
class AiBrainLuaBindings {
public:
    AiBrainLuaBindings(LuaInitGroups&,AiBrainLuaHost&);
private:
    CScrLuaClassBinder mClass;
    std::vector<std::unique_ptr<CScrLuaBinder>> mMethods;
};
} // namespace Moho
