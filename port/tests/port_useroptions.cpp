#include "../src/moho/UserOptions.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/LuaCallObserver.h"
#include "useroptions_fixture.h"

namespace optiontest {
using namespace Moho;
struct Native {
    ScriptState state;
    lua_State* L=state.Get();
    void Script(const std::string& code) {
        Check(!state.Run(code,"@fixture") && !lua_gettop(L));
    }
    LuaObject Global(const char* name) {
        lua_getglobal(L,name);
        LuaObject value(L,-1);
        lua_pop(L,1);
        return value;
    }
    std::string Result() {
        lua_getglobal(L,"result");
        std::string s=lua_tostring(L,-1);
        lua_pop(L,1);
        return s;
    }
    int Integer(const char* key) { return GetUserOptionInteger(L,key); }
    U Number(const char* key) {
        float value=GetUserOptionNumber(L,key);
        U bits;
        std::memcpy(&bits,&value,4);
        return bits;
    }
    bool Boolean(const char* key) { return GetUserOption(L,key); }
    std::string Text() { return GetUserOptionString(L,"text"); }
    std::string Name() { return GetUserProfileName(L); }
    void Create(const char* name) { EnsureUserProfile(L,name); }
    void Apply() { ApplyUserOptions(L); }
    void Custom(const char* name) {
        SetCustomOptionData(name,Global("first"),Global("second"));
        Check(!lua_gettop(L));
    }
    void Errors() {
        // Trigger the actual Lua failures on x64. x86 checks each typed
        // exception record without unwinding across the fixture runtime.
        Script("function import() return setmetatable({},{__index=function() error('index') end}) end");
        for (int i=0;i<2;++i) {
            Check(!Integer("error") && !Number("error") && !Boolean("error"));
            Check(Text().empty() && Name().empty());
            Apply();
            Custom("error");
            Create("error");
            Check(!lua_gettop(L));
            Script("function import() local function bad() error('bad') end return {GetOption=bad,"
                   "GetCurrentProfile=bad,Apply=bad,SetCustomData=bad,ProfilesExist=bad} end");
        }
        Check(!GetUserOptionInteger(nullptr,"missing") && GetUserProfileName(nullptr).empty());
    }
};
} // namespace optiontest
int main(int argc,char** argv) { return optiontest::Run<optiontest::Native>(argc,argv); }
