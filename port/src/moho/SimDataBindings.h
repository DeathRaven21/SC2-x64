#pragma once
#include "AiBrainLua.h"
#include "CommandLine.h"
#include "LuaBinder.h"

namespace Moho {
struct ResourceFactoryHost;

// The same arguments drive Lua's command-line functions, initial-unit
// selection and the AI. A supplied host is borrowed for the VM's lifetime.
class SimScriptHost : public AiBrainLuaHost {
public:
    explicit SimScriptHost(int argc=0,const char* const* argv=nullptr) : arguments(argc,argv) {}
    const CommandLine& Arguments() const override { return arguments; }
    CommandLine arguments;
    ResourceFactoryHost* resources=nullptr;
};

class Sim;
class SimDataForms {
public:
    explicit SimDataForms(LuaInitGroups&,Sim* =nullptr);
private:
    CScrLuaBinder mParse,mShake;
};

void RegisterSimDataBindings(lua_State*,SimScriptHost* =nullptr);
} // namespace Moho
