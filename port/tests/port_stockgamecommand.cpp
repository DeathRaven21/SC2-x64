#include "stock_frontend_native.h"
#include "GameCommand.h"
#include "WldSessionLua.h"
#include <cstring>

namespace {
using namespace Moho;
using stockskirmish::Require;
struct Mount {
    explicit Mount(const char* assets) {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        auto* fs=DISK_GetFileSystem();
        for (auto* file:{"lua.old","loc_US.scd","ui.scd","fonts.scd"})
            fs->AddSearchPath(file,"/",false);
        for (auto* file:{"maps.scd","z_diff1.scd"}) {
            auto path=std::string(assets)+"/"+file;
            fs->AddSearchPath(path.c_str(),"/",false);
        }
    }
    ~Mount() { DISK_SetFileSystem({}); }
};
struct Test : stockfrontend::Context {
    WldSessionLua world{phase,launches};
    std::string error;
    GameCommand start;
    Test() {
        world.Register(L);
        const char* args[]{"app","/faction","1"};
        command=CommandLine(3,args);
        command.Register(L);
        EnsureUserProfile(L,"Default");
        Require(!prefs.HasFile() && GetUserProfileName(L)=="Default","private launch profile");
        start.user=L;
        start.message=[this](auto* title,auto* text) {
            Require(!std::strcmp(title,"StartScenario Error"),"launch error title");
            error=text;
        };
    }
    void Run(const std::string& name,bool perf,unsigned armies) {
        auto path=GameCommand::MapPath(name.c_str());
        if (!start.StartScenario(path.c_str(),perf)) throw std::runtime_error(error);
        auto session=launches.Take();
        Require(session && phase.phase==1 && session->mInfo && session->mInfo->AsNew(),"local launch");
        auto& info=*session->mInfo->AsNew();
        std::printf("%s performance=%d armies=%zu teams=%zu player=%u\n",session->mName.c_str(),
                    int(perf),info.mArmies.size(),info.mTeamInfo.size(),session->mLocalIndex);
        Require(info.mArmies.size()==armies && info.mTeamInfo.size()==armies,"launch armies");
        Require(!session->mReplay && !session->mFlag24 && !session->mLocalIndex,"local player");
        Require(!_stricmp(session->mName.c_str(),("/maps/"+name+"/"+name+".scmap").c_str()),"launch map");
        if (perf) Require(info.mRandomSeed==2071971,"performance seed");
        Require(!lua_gettop(L) && !prefs.HasFile(),"clean user VM");
    }
};
} // namespace

int main(int argc,char** argv) {
    try {
        Mount mount(argc>1?argv[1]:".");
        Test t;
        // MapUtils.GetExtraArmies checks teams.ExtraArmies. This map stores
        // the optional army under customprops, leaving the eight FFA slots.
        t.Run("SC2_MP_001",false,8);
        t.Run("SC2_MP_001",true,8);
        t.Run("SC2_CA_U01",false,4);
        Require(!t.start.StartScenario("/maps/missing/missing_scenario.lua",false),"missing scenario");
        Require(!t.launches.Pending() && t.error.find("Unable to launch /maps/missing/")==0,
                "failed launch stays out of queue");
        std::puts("stockgamecommand passed");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr,"stockgamecommand: %s\n",error.what());
        return 1;
    }
}
