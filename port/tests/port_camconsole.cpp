#include "camera_region_native.h"
#include "camconsole_fixture.h"
#include "../src/moho/CameraConsole.h"
#include "../src/moho/ThreadDispatch.h"
#include "gpg/Log.h"

namespace camconsole {
using namespace Moho;
struct CameraLog final : gpg::LogTarget {
    CameraLog() { gpg::GetLogBuffer()->AddTarget(this); }
    void OnMessage(int level,const std::string& s,const std::vector<std::string>&,int) override {
        if (level==1) std::printf("<%s>",s.c_str());
    }
};
struct Player : Native {
    Console console;
    draw::CameraCommands commands{console,list};
    void Describe(const char* name) {
        auto* cmd=console.Find(name);
        Check(cmd);
        std::printf("%s %s\n",cmd->Name(),cmd->Help());
    }
    void Execute(const char* command) { console.Execute(command); }
    void Record() {
        Native::Record();
        Print(c->View().lod);
        Print(c->OtherView().lod);
    }
};
} // namespace camconsole

int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    camconsole::CameraLog log;
    int rc=camconsole::RunCommands<camconsole::Player>(argc,argv);
    return rc;
}
