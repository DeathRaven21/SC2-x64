#pragma once
#include "wldmap_fixture.h"
#include "ruleboot_fixture.h"

namespace wldboot {
using namespace wldmap;
inline U preloads,evictions,textures;
inline void Preload(const char* name) {
    Verify(!std::strcmp(name,"/gamedata/bp.scd"));
    ++preloads;
}
inline void Evict(const char* name) {
    Verify(!std::strcmp(name,"/gamedata/bp.scd"));
    ++evictions;
}
inline void Texture(const char* path) {
    ++textures;
    Text(path);
}
inline constexpr const char* check=
    "assert(entered and type(__active_mods)=='table' and type(__blueprints)=='table' "
    "and type(categories)=='table' and type(PrefetchSession)=='function')";
inline void Trace(bool success,U types,U props,U handles) {
    Print(U(success)); Print(types); Print(props); Print(handles); Print(opened);
    Print(preloads); Print(evictions); Print(textures);
    Verify(preloads==1 && evictions==1 && handles==textures);
    std::putchar('\n');
}
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):128;
    auto dir="tmp_wldboot_"+std::to_string(_getpid());
    Verify(!_mkdir(dir.c_str()));
    std::vector<std::string> files;
    auto save=[&](const char* path,const std::string& data) {
        files.push_back(dir+"/"+path);
        disk_fixture::Save(files.back().c_str(),disk_fixture::Bytes(data.begin(),data.end()));
    };
    save("TerrainTypes.lua",terrainlua::Script(42));
    save("RuleInit.lua","__blueprints={} __active_mods.rule_marker=37");
    save("SessionInit.lua",
         "entered=type(categories)=='table' and type(__blueprints)=='table' "
         "and __active_mods.rule_marker==37 and type(PrefetchSession)=='function' "
         "shadow=__active_mods[1] and __active_mods[1].shadowdir");
    for (auto* path:{"level.info.bdf","level.hfield.bdf","level.collision2.bdf",
                     "level.mapobjs.bdf"}) save(path,"x");
    {
        Host host(dir.c_str());
        for (U i=0;i<n;++i) {
            opened=preloads=evictions=textures=0;
            Generate(worldload::field,info,i);
            GenerateInfo(i);
            worldload::Collision(i);
            GenerateRecords(i);
            Print(i);
            host.Run(i%5==4?"/maps/missing.scmap":"/maps/level.scmap",ruleboot::Mods(i),i);
        }
    }
    for (auto& path:files) Verify(!std::remove(path.c_str()));
    Verify(!_rmdir(dir.c_str()));
    return 0;
}
} // namespace wldboot
