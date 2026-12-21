#pragma once
#include "freshspawn_native.h"
#include "../src/moho/PropCreate.h"

namespace freshscript {
using namespace freshproduction;
using namespace Moho;
inline void Probe(lua_State* L,const std::string& code) {
    if (!gpg::LoadLuaChunk(L,code.c_str(),"@probe") && !lua_pcall(L,0,0,0)) return;
    std::fprintf(stderr,"session: %s\n",lua_tostring(L,-1));
    std::abort();
}

template<class Bindings,class Trial,class Play>
static void Test(const Trial& d,Play play) {
    bindtest::EntitiesSession catalog(d.records.c_str());
    if (d.inputUnits || d.inputProps) ReadCatalog(catalog,d.inputUnits,d.inputProps);
    catalog.Publish();
    ScriptState source;
    HeightMap heights(d.map.w,d.map.h);
    LaunchInfoNew launch;
    freshgame::Prepare(launch,source,d,&heights);
    launch.mCommandSources.push_back({0,"host",0});
    LuaInitGroups groups;
    UnitEconomyBindings methods(groups);
    mapbdf::Reader input;
    CDiskWatchHost watch;
    auto* first=groups.sim.First();
    Bindings bindings(groups);
    if (d.order==123) for (auto* f=groups.sim.First();f!=first;f=f->Next())
        std::printf("%s [%s] [%s]\n",f->Name(),f->Category(),f->Help());
    {
        SimBoot boot;
        SimInit init{mapcosts::source,&groups,&input,nullptr,false,Script,{}};
        SimSessionOptions options;
        options.noProps=true;
        options.watch=&watch;
        boot.Launch(launch,*catalog.rules,init,options);
        auto& s=boot.State();
        Run(s.mLua,Check());
        play(s,d);
        boot.DestroySession();
        s.mEntities->Update();
        armycreate::Show(ActivePropInstances());
        Trace(s.mLua);
        std::putchar('\n');
    }
    Verify(watch.Empty() && !ScrDiskWatcherTask::InstanceCount() && !ActivePropInstances());
}

template<class Trial,class Bindings,class Play>
int Cases(int argc,char** argv,Play play) {
    bindtest::Entities host;
    DISK_SetFileSystem(std::make_unique<freshproduction::Files>());
    Register();
    RULES_RegisterReflection();
    UNIT_RegisterBlueprintReflection();
    gpg::SER_RunHelpers();
    int n=argc>1 ? std::atoi(argv[1]):16;
    for (int i=0;i<n;++i) Test<Bindings>(Trial(i),play);
    return 0;
}
} // namespace freshscript
