#include "GameDisplaySettings.h"
#include "GameDisplayCommands.h"
#include "D3DDevice.h"
#include "ScriptState.h"
extern "C" {
#include <lua.h>
}
#include "gamedisplaysettings_fixture.h"

namespace displaysettings {
using namespace Moho;
struct Native {
    ScriptState vm;
    GameDisplayHost display;
    GameDisplayHost::Context context;
    GameWindowsHost windows;
    GameDisplaySetup setup{windows};
    Console console;
    GameDisplayCommands commands{console,setup};
    Native() {
        display.user=vm.Get();
        context.heads.resize(2);
        display.context=[this]() -> const GameDisplayHost::Context& { Context();return context; };
        windows.primary.display=&display;
        auto& settings=setup.settings;
        settings.modes=Modes;
        settings.adapterClass=Class;
        settings.maxAnisotropy=Anisotropy;
        Check(!vm.Run(script,"@fixture"));
    }
    std::string Options() {
        auto* L=vm.Get();
        lua_pushliteral(L,"");lua_setglobal(L,"result");
        CD3DDevice::graphicsFidelitySupported=Graphics();
        CD3DDevice::shadowFidelitySupported=Shadows();
        CD3DDevice::waterFidelitySupported=Water();
        context.pixelProfile=Pixel();
        context.heads[0].samples=Samples();
        setup.allowAdapterOptions=Allow();
        setup.settings.Register(display,Windowed(),Allow());
        console.Execute("SC_SecondaryAdapter");
        console.Execute(Windowed()?"SC_SecondaryAdapter true":"SC_SecondaryAdapter TRUE");
        Check(lua_gettop(L)==0);
        lua_getglobal(L,"result");
        std::string result=lua_tostring(L,-1);
        lua_pop(L,1);
        return result;
    }
};
} // namespace displaysettings
int main(int argc,char** argv) { return displaysettings::Run<displaysettings::Native>(argc,argv); }
