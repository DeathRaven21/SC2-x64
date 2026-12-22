#include "../src/moho/UserPrefs.h"
#include "gpg/Log.h"
#include "userprefstext_fixture.h"
#include <sstream>
extern "C" {
#include <lua.h>
#include <lauxlib.h>
}
namespace prefstext {
using namespace Moho;
struct Native final : gpg::LogTarget {
    CUserPrefs prefs;
    Capture* current=nullptr;
    Native() { gpg::GetLogBuffer()->AddTarget(this); }
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        if (current) current->OnMessage(category,text);
    }
    void Print(Capture& out,const std::string& input) {
        auto* L=prefs.State();
        std::string script="return "+input;
        Check(!luaL_loadbuffer(L,script.c_str(),script.size(),"@profile"));
        Check(!lua_pcall(L,0,1,0));
        prefs.WriteObject("root",LuaObject(L,-1));
        lua_pop(L,1);
        current=&out;
        prefs.Log();
        current=nullptr;
        std::ostringstream stream;
        prefs.WriteText(stream);
        Check(out.text==stream.str() && !lua_gettop(L));
        // The emitted assignments must also parse in a new Lua state.
        ScriptState fresh;
        Check(!fresh.Run(out.text,"@serialized") && !lua_gettop(fresh.Get()));
    }
};
} // namespace prefstext
int main(int argc,char** argv) {
    Moho::CUserPrefs prefs;
    prefs.WriteObject("self",prefs.Root());
    std::ostringstream text;
    bool rejected=false;
    try { prefs.WriteText(text); } catch (const Moho::LuaRuntimeError&) { rejected=true; }
    prefstext::Check(rejected && !lua_gettop(prefs.State()));
    return prefstext::Cases<prefstext::Native>(argc,argv);
}
