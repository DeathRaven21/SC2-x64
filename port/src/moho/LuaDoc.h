#pragma once
#include "Console.h"
#include "LuaBinder.h"

namespace Moho {

// A supplied form registry must outlive its command. The global console
// uses metadata from the bindings implemented by this build.
void WriteLuaDoc(const LuaInitGroups&);                                        // 0x501ed0
class LuaDocCommand {
public:
    explicit LuaDocCommand(Console&,const LuaInitGroups* groups=nullptr);
private:
    CConFunc mCommand;
};

} // namespace Moho
