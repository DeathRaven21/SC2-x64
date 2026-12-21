#pragma once
#include "ConsoleOutput.h"
#include "LuaObject.h"
#include "gpg/RPointerType.h"

namespace Moho {

class CLuaConOutputHandler : public IConOutputHandler, public gpg::RObject {
public:
    explicit CLuaConOutputHandler(const LuaObject& callback) : mCallback(callback) {} // 0x4227a0
    ~CLuaConOutputHandler() override = default; // 0x4228b0
    void Output(const char* text) override { mCallback.Call(text); } // 0x422800
    gpg::RType* GetClass() const override;           // 0x422760
    gpg::RRef GetDerivedObjectRef() override;        // 0x422780

private:
    LuaObject mCallback;                             // x86 +0x10
};

struct LuaConsole {
    static const LuaBinding bindings[2];
    static void RegisterReflection();                // 0x422910
    static void Register(lua_State*);
};

} // namespace Moho

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::CLuaConOutputHandler>
    = ".PAVCLuaConOutputHandler@Moho@@";
} // namespace gpg
