#include "WldMap.h"
#include "BackgroundTask.h"
#include "DiskBootstrap.h"
#include "ScenePostProcess.h"
#include "ScriptState.h"
#include "WldTerrainRes.h"
extern "C" {
#include <lua.h>
}
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "wldmap_fixture.h"

namespace wldmap {
using namespace Moho;
struct Native {
    ScriptState state;
    CDiskWatchHost watch;
    Input input;
    CBackgroundTaskControl control;
    std::unique_ptr<CWldMap> map;
    explicit Native(const char* dir) {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        DISK_GetFileSystem()->AddSearchPath(dir,"/lua/common",true);
        DISK_GetFileSystem()->AddSearchPath(dir,"/maps",true);
        CheckSimulationSurface();
    }
    ~Native() { DISK_SetFileSystem({}); }
    void CheckSimulationSurface() {
        Generate(worldload::field,info,1);
        worldload::Collision(1);
        const gpg::Vector3 point{.5f,810,.5f};
        auto mapOnly=STIMap::LoadTerrain("/maps/level.scmap",&input);
        Verify(mapOnly && mapOnly->HighestAt(point)==1301.f);
        STIMap copy(*mapOnly);
        mapOnly.reset();
        Verify(copy.HighestAt(point)==1301.f);

        auto bare=STIMap::LoadTerrain("/maps/empty.scmap",&input);
        Verify(bare && bare->HighestAt(point)==float(bare->TerrainHeight(point.x,point.z)));
        worldload::Collision(1,3);
        Verify(!STIMap::LoadTerrain("/maps/level.scmap",&input));
    }
    void Begin(U i) {
        WLD_IgnorePropsWhenLoading=int(i%5);
        map=std::make_unique<CWldMap>(&watch,&input);
        Verify(!watch.Empty() && !map->mTerrain && !map->mProps && map->mPath.empty());
    }
    bool Load(const char* name) {
        std::vector<std::string> names;
        bool result=map->LoadTerrain(*DISK_GetFileSystem(),name,state.Get(),control,names);
        Verify(lua_gettop(state.Get())==0);
        Print(U(names.size()));
        for (auto& path:names) Text(path);
        return result;
    }
    bool Props(const char* name) {
        return map->LoadProps(*DISK_GetFileSystem(),name,control);
    }
    void Notify(U action,bool wrong) {
        auto name=map->mPath;
        if (wrong) name+="~";
        else for (char& c:name) if (c>='a' && c<='z') c-=32;
        watch.Notify({name,action,1});
        Print(opened);
    }
    bool Reload() { return map->ReloadInfo(); }
    void Trace() {
        auto& terrain=*map->mTerrain;
        Text(terrain.Map().MapName());
        STIMap copy(terrain.Map());
        Verify(copy.MapName()==terrain.Map().MapName());
        auto& post=map->mPost;
        Text(post.paths[0]);
        Text(post.paths[2]);
        draw::ScenePostProcess renderer;
        Verify(renderer.ApplySettings(post));
        auto& s=renderer.Settings();
        Print(U(s.enabled));
        for (float v:{s.gain,s.sigma,s.strength}) Print(Bits(v));
        Print(U(s.iterations));
        Print(Bits(s.spacing));Print(Bits(s.spacingScale));
        auto& star=s.star;
        Print(U(star.enabled));Print(Bits(star.threshold));Print(star.rays);
        for (float v:{star.angle,star.spacing,star.tint,star.attenuation,star.strength}) Print(Bits(v));
        Print(star.passes);
        for (float v:post.parameters) Print(Bits(v));
        auto& f=s.focus;
        Print(U(f.enabled));
        for (float v:{f.nearOffset,f.farOffset,f.sharpenNear,f.sharpenFar,
                     f.strength,f.fade,f.base}) Print(Bits(v));
        Print(terrain.SunDirection());
        auto& props=map->mProps->mProps;
        Print(U(props.size()));
        for (auto& p:props) {
            Text(p.name);
            Print(Bits(p.scale)); Print(U(p.flag));
        }
    }
    std::shared_ptr<CWldTerrainRes> terrainCopy;
    std::shared_ptr<CWldProps> propCopy;
    void Retain() {
        Verify(map->mTerrain.use_count()==1 && map->mProps.use_count()==1);
        terrainCopy=map->mTerrain;
        propCopy=map->mProps;
        struct Other {};
        Verify(!std::get_deleter<Other>(terrainCopy) && !std::get_deleter<Other>(propCopy));
    }
    void End() {
        map.reset();
        Verify(watch.Empty());
        Verify(terrainCopy.use_count()==1 && propCopy.use_count()==1);
        terrainCopy.reset();
        propCopy.reset();
    }
};
} // namespace wldmap

int main(int argc,char** argv) {
    return wldmap::Run<wldmap::Native>(argc,argv);
}
