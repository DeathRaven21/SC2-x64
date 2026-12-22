#include "MainMenu.h"
#include "LuaTable.h"
#include "LuaUtility.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
void MainMenu::RequestCredits() {
    if (!host.lua) return;
    auto settings=LuaImportedField(host.lua,"/lua/ui/frontendsettings.lua","frontend_settings");
    if (LuaIsNil(settings)) return;
    if (host.pauseBackdrop) host.pauseBackdrop(true);
    Activate(false);
    if (host.creditsFinished) {
        creditsPending=true;
        host.creditsFinished([this]{ EndCredits(); });
    }
    auto movie=LuaRawField(settings,"credits_movie");
    if (movie.Push()) {
        auto* text=lua_tostring(host.lua,-1);
        std::string path=text?text:"";
        lua_pop(host.lua,1);
        if (host.creditsMovie) host.creditsMovie(path.c_str());
    }
    if (host.showCredits) host.showCredits(true);
}

void MainMenu::EndCredits() {
    if (host.pauseBackdrop) host.pauseBackdrop(false);
    Activate(true);
    creditsPending=false;
    if (host.creditsFinished) host.creditsFinished({});
}
} // namespace Moho
