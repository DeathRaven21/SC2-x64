#include "blueprint_types.h"
#include "../src/moho/SimBoot.h"
#include "../src/moho/LaunchInfo.h"
#include "../src/moho/LuaBinder.h"
#include "../src/moho/GameRulesImpl.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimulationControl.h"
#include "../src/moho/MeshBlueprint.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/Disk.h"
#include "gpg/Bdf.h"
#include "gpg/LuaChunk.h"
extern "C" {
#include <lua.h>
}
using BaseIO=gpg::BdfIO;
#include "siminit_fixture.h"

namespace siminit {
using namespace Moho;
struct ShutdownProbe final : CSimConVarInstanceBase {
    Sim& sim;
    bool& released;
    ShutdownProbe(Sim& owner,bool& done) : CSimConVarInstanceBase("ShutdownProbe"),sim(owner),released(done) {}
    void Apply(const ConsoleArgs&) override { std::abort(); }
    void* Value() override { std::abort(); }
    gpg::RRef Ref() override { std::abort(); }
    ~ShutdownProbe() override {
        Require(!released && !sim.mOccupancy && !sim.mPathGrids && !sim.mGroupPlanner);
        Require(!sim.mEntities && !sim.mCommandManager && !sim.mResearchCommands);
        Require(SIM_FromLua(sim.mLua)==&sim);
        released=true;
    }
};
struct Files final : CVirtualFileSystem {
    void Reset(const DiskMappings&,const char*) override { std::abort(); }
    void AddSearchPath(const char*,const std::string&,bool,const char*) override { std::abort(); }
    std::string Resolve(const char* name,DiskFileInfo* info) override { Require(!info);return mapcosts::Virtual(name); }
    std::string ToVirtual(const char*) override { std::abort(); }
    bool GetInfo(const char*,DiskFileInfo*) override { std::abort(); }
    std::vector<std::string> List(const char*,const char*,bool) override { std::abort(); }
    std::vector<std::string> ListDirectories(const char*) override { std::abort(); }
};

void Run(lua_State* L,const char* code) {
    Require(!gpg::LoadLuaChunk(L,code,"@fixture") && !lua_pcall(L,0,0,0));
}
struct Form : CScrLuaInitForm {
    Form(LuaInitGroup& group,const char* mark) : CScrLuaInitForm(group,mark,"test","") {}
    void Apply(lua_State* L) const override {
        Require(SIM_FromLua(L) && SIM_FromLua(L)->mLua==L);
        order+=*Name();
        Run(L,*Name()=='C' ? "stages='C'" : "stages=stages..'S'");
    }
};
bool Load(lua_State* L,const char* path) {
    Run(L,Script(path));
    if (trial&8) throw LuaRuntimeError("synthetic error");
    return true;
}
bool TerrainTypes(STIMap& map,lua_State* L) {
    Require(SIM_FromLua(L)->mMap==&map);
    Run(L,Terrain().c_str());
    return true;
}
static void Test() {
    auto data=Case();
    LuaInitGroups groups;
    Form core(groups.core,"C"),sim(groups.sim,"S");
    ScriptState source;
    RRuleGameRulesImpl rules(source.Get());
    if (trial%3) {
        auto r=Mesh();
        auto bp=std::make_unique<RMeshBlueprint>(r.name,&rules);
        bp->mIconFadeInZoom=r.zoom;
        bp->mUniformScale=r.scale;
        bp->mSortOrder=r.sort;
        bp->mCastShadow=r.shadow;
        rules.mBlueprints.push_back(std::move(bp));
    }
    LaunchInfoNew launch;
    launch.mMap=std::make_unique<STIMap>(data.w,data.h);
    auto* map=launch.mMap.get();
    for (U j=0;j<Players();++j) launch.mCommandSources.push_back({Id(j),Name(j),Pauses(j)});
    launch.mUnknown68=Focus();launch.mUnknown6c=Language();
    mapbdf::Reader input;
    auto* f=Trace()?std::fopen("siminit64.tmp","w+b"):nullptr;
    Require(!Trace() || f);
    bool released=false;
    {
        auto owner=std::make_unique<SimBoot>();
        auto& boot=*owner;
        boot.InitializeMap(launch,rules,{mapcosts::source,&groups,&input,f,NavigationTrace(),Load,TerrainTypes});
        auto& s=boot.State();
        Require(groups.core.Initialized() && groups.sim.Initialized());
        Require(rules.AttachedStates().size()==1 && rules.AttachedStates()[0].state==s.mLua);
        Require(!launch.mMap && s.mMap==map && s.mRules==&rules && s.mOccupancy && s.mGroupPlanner);
        Require(SIM_FromLua(s.mLua)==&s && s.mLogFile==f);
        Show(boot.NavDesync());
        Show(s.mBeatComplete);Show(s.mConsole.mSender);
        Show(s.mPausedBy);Show(s.mRequestSource);Show(s.mRequestTarget);
        Show(s.mFocusArmy);Show(s.mPreviousFocusArmy);
        auto& control=SIM_Control(s);
        Show(control.traceEnabled);Show(control.rounds);
        Show(s.mPathGrids->costs.size());Show(s.mPathGrids->regions.size());
        Show(s.mSync.mTotal);
        for (unsigned j=0;j<4;++j) Show(s.mSync.mState[j]);
        launch.mCommandSources.clear();
        Require(control.players.size()==Players() && s.mConsole.mNames.size()==Players());
        auto player=control.players.cbegin();
        for (U j=0;j<Players();++j,++player) {
            Require(s.mConsole.mNames[j]==Name(j));
            Show(player->id);Show(player->pauses);
        }
        s.mConsole.mValues.emplace_back(std::make_unique<ShutdownProbe>(s,released));
        std::printf("%s ",SIM_LogName(trial&2 ? "logs/":"logs/long-folder/",trial*31337).c_str());
    }
    Require(released && rules.AttachedStates().empty());
    std::string text;
    if (f) {
        auto length=std::ftell(f);
        Require(length>0 && length<65536);
        text.resize(length);
        std::rewind(f);
        Require(std::fread(text.data(),1,text.size(),f)==text.size());
        std::fclose(f);
        std::remove("siminit64.tmp");
    }
    Finish(text);
    if (trial%16==0) {
        order.clear();
        mapbdf::mounted=false;
        launch.mMap=std::make_unique<STIMap>(data.w,data.h);
        bool rejected=false;
        try {
            SimBoot missing;
            missing.InitializeMap(launch,rules,{mapcosts::source,&groups,&input,nullptr,false,Load,TerrainTypes});
        } catch (const std::runtime_error& e) {
            rejected=std::string(e.what())=="unable to initialize simulation path costs";
        }
        Require(rejected && rules.AttachedStates().empty());
    }
}
} // namespace siminit

int main(int argc,char** argv) {
    using namespace Moho;
    RULES_RegisterReflection();
    MESH_RegisterReflection();
    gpg::SER_RunHelpers();
    bptest::Describe<RRuleGameRulesImpl>();
    DISK_SetFileSystem(std::make_unique<siminit::Files>());
    for (;siminit::trial<unsigned(argc>1?std::atoi(argv[1]):128);++siminit::trial) siminit::Test();
    DISK_SetFileSystem({});
}
