#include "gamecolors_fixture.h"
#include "../src/moho/GameColors.h"
#include "../src/moho/DiskBootstrap.h"
#include "../src/moho/BackgroundTask.h"
extern "C" {
#include <lua.h>
}

namespace palette {
using namespace Moho;
struct Native {
    GameColors colors;
    int Count() { return colors.PlayerCount(); }
    Color Civilian() { return colors.Civilian(); }
    Color Unidentified() { return colors.Unidentified(); }
    Color Primary(int i,int f) { return colors.Primary(i,f); }
    Color Secondary(int i,int f) { return colors.Secondary(i,f); }
    Color Icon(int i,int f) { return colors.Icon(i,f); }
    int Army(Color c) { return colors.ArmyIndex(c); }
    std::string Name(int i) { return colors.PlayerString(i); }
    void CheckStack() {
        Check(!lua_gettop(colors.Environment().State()));
        Check(colors.PlayerString(1000).empty() && !colors.Icon(1000,1000));
    }
};
} // namespace palette

int main(int argc,char** argv) {
    using namespace Moho;
    DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
    DISK_GetFileSystem()->AddSearchPath(palette::Directory,"/lua/common",true);
    int result=palette::Run<palette::Native>(argc>1 ? std::atoi(argv[1]) : 512,
                                             argc>1 && !std::strcmp(argv[1],"--input"));
    DISK_SetFileSystem({});
    return result;
}
