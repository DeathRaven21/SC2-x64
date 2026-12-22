#include "FrontendPlayer.h"
#include "UserPrefs.h"
#include "frontplayer_fixture.h"
extern "C" {
#include <lua.h>
}

namespace frontplayer {
struct Native {
    Moho::CUserPrefs prefs;
    Moho::FrontendPlayer host{false,User,Display};
    void SetProfile(const std::string& profile) {
        Moho::ScriptState user;
        Check(!user.Run("input="+profile,"@frontplayer"));
        lua_getglobal(user.Get(),"input");
        prefs.WriteObject("profile",Moho::LuaObject(user.Get(),-1));
        lua_pop(user.Get(),1);
    }
    void Select(bool platform,bool active) {
        host.platform=platform;
        host.prefs=active?&prefs:nullptr;
    }
    std::string Raw() const {
        auto name=host.PlatformName();
        return name.Data()?name.Text():"[null]";
    }
    std::string Name() const { return host.Name(); }
};
} // namespace frontplayer
int main(int argc,char** argv) { return frontplayer::Run<frontplayer::Native>(argc,argv); }
