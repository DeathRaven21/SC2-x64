#include "savewrite_fixture.h"
#include "gsmgame_native.h"
#include "../src/moho/Disk.h"
#include "../src/moho/LaunchInfo.h"
#include "../src/moho/SavedGameWriter.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include "lua.h"
}

namespace savewrite {
using namespace Moho;
using namespace gpg;

struct Resolver : CVirtualFileSystem {
    void Reset(const DiskMappings&,const char*) override { std::abort(); }
    void AddSearchPath(const char*,const std::string&,bool,const char*) override { std::abort(); }
    std::string ToVirtual(const char*) override { std::abort(); }
    bool GetInfo(const char*,DiskFileInfo*) override { std::abort(); }
    std::vector<std::string> ListDirectories(const char*) override { std::abort(); }
    std::string Resolve(const char* name,DiskFileInfo* flag) override {
        Check(!flag && std::string(name)=="/coderes/engine/boxart_neutral.png");
        return preview;
    }
    std::vector<std::string> List(const char*,const char*,bool) override { std::abort(); }
};
static LuaObject Global(lua_State* L,const char* name) {
    lua_getglobal(L,name);
    LuaObject value(L,-1);
    lua_pop(L,1);
    return value;
}

struct Native {
    Native() {
        DISK_SetFileSystem(std::make_unique<Resolver>());
        SESSION_RegisterSavedGame();
        SER_RunHelpers();
        // Interrupted host requests cannot receive Complete. Discard their
        // temporary file without truncating the previous game.
        auto path="save-abort-"+std::to_string(_getpid())+".tmp";
        Write(path,"!",1);
        {
            SavedGameWriter writer(path,"example");
            Check(writer.Begin({}));
        }
        Check(!std::fopen((path+".NEW").c_str(),"rb"));
        auto* old=std::fopen(path.c_str(),"rb");
        Check(old && std::fgetc(old)=='!' && std::fgetc(old)==EOF && !std::fclose(old));
        Check(!std::remove(path.c_str()));
    }
    ~Native() { DISK_SetFileSystem({}); }

    static void Save(U i) {
        ScriptState state;
        Check(!state.Run(Script(i),"@fixture"));
        auto* L=state.Get();
        std::shared_ptr<LaunchInfoNew> launch;
        if (saveheader::HasOriginal(i)) {
            launch=std::make_shared<LaunchInfoNew>();
            launch->mScenarioMods=saveheader::Name(i,24);
            launch->mScenarioInfo=saveheader::Name(i,25);
            launch->mRandomSeed=saveheader::Seed(i);
        }
        std::vector<std::string> names;
        for (U j=0;j<saveheader::Count(i);++j) names.push_back(saveheader::Name(i,j));
        auto header=CaptureGameHeader(saveheader::Name(i,21),int(saveheader::Focus(i)),names,
                                      Global(L,"scenario"),launch);
        SavedGameWriter::Callback done;
        if (Callback(i)) done=[](const SimSaveResult& result) { Done(result.success,result.error); };
        SavedGameWriter request(destination,Caption(i),Global(L,"done"),done);
        Check(request.Begin(std::move(header))==Opens(i));
        if (Opens(i)) {
            auto session=std::make_shared<SSessionSaveData>();
            for (auto& entry:sessionser::Inputs(i)) session->mSelectionSets.emplace(entry);
            SavedGameManager manager;
            manager.mPresent=Manager(i);
            if (manager.mPresent) {
                manager.mIndex=Index(i);
                gsmgame::Fill(manager.mGame,i);
            }
            request.WriteSession(session,manager);
            SSavedGameArmyInfo tail{saveheader::Name(i,35)};
            request.Writer().Write(RTYPE_Of<SSavedGameArmyInfo>(),&tail,nullptr);
            request.Complete({Success(i),Error(i)});
        }
        Check(!lua_gettop(L) && !state.Run(VerifyScript(i),"@verify"));
    }
};
} // namespace savewrite

int main(int argc,char** argv) {
    return savewrite::Run<savewrite::Native>(argc>1 ? std::atoi(argv[1]):128,"savewrite64-");
}
