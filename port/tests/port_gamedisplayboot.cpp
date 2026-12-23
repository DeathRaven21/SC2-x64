#include "CommandLine.h"
#include "D3DDevice.h"
#include "GameDisplaySetup.h"
#include "UserPrefs.h"
#include "gamedisplaysetup_fixture.h"

namespace displaysetup {
using namespace Moho;
struct Native {
    GameWindowsHost host;
    GameDisplayHost display;
    CUserPrefs prefs;
    GameDisplayHost::Context active;
    GameDisplaySetup setup{host};
    Native() {
        host.primary.display=&display;
        display.option=Integer;
        display.context=[this]() -> const GameDisplayHost::Context& {
            Active();
            active.vertexProfile=Vertex();
            active.pixelProfile=Pixel();
            return active;
        };
        setup.text=Text;
        setup.nearestMonitor=[](WindowPoint p) {
            auto r=Monitor(p.x,p.y);
            return gpg::Rect2i{r.left,r.top,r.right,r.bottom};
        };
        setup.create=[this](const std::string& name,bool max,WindowPoint p,auto& mode) {
            return Create(name.c_str(),max,p.x,p.y,mode,host.primary.configuring && host.secondary.configuring);
        };
        setup.registerOptions=Register;
        setup.initializeMovies=Movie;
    }
    void Init(int argc,const char* const* argv) {
        host.primary.prefs=Stored()?&prefs:nullptr;
        if (Stored()) for (const char* key:{"Windows.Main.x","Windows.Main.y","Windows.Main.width","Windows.Main.height"})
            prefs.WriteInt(key,Pref(key,-1));
        setup.allowAdapterOptions=Allow();
        host.primary.configuring=host.secondary.configuring=false;
        bool ok=setup.Initialize(CommandLine(argc,argv));
        Check(host.primary.configuring==host.secondary.configuring);
        Result(ok,host.primary.configuring,setup.allowAdapterOptions,CD3DDevice::windowsCursor);
    }
};
} // namespace displaysetup
int main(int argc,char** argv) { return displaysetup::Run<displaysetup::Native>(argc,argv); }
