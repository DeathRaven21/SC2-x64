#include "BackgroundTask.h"
#include "DiskBootstrap.h"
#include "HeightMap.h"
#include "ScriptState.h"
#include "SkyDome.h"
#include "WldTerrainRes.h"
#include "gpg/Bdf.h"
extern "C" {
#include <lua.h>
}
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "worldload_fixture.h"

namespace worldload {
using namespace Moho;
static void Validate(lua_State* script);
struct Resources : ID3DDeviceResources {
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* path,ResourceWatcher* watcher,
                                                  bool fallback) override {
        Check(!watcher && fallback);
        TextureRequest(path);
        return {};
    }
};
struct Native {
    ScriptState state;
    Input input;
    CBackgroundTaskControl task;
    CWldTerrainRes terrain;
    explicit Native(const char* dir) {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        DISK_GetFileSystem()->AddSearchPath(dir,"/lua/common",true);
        Validate(state.Get());
    }
    ~Native() { DISK_SetFileSystem({}); }
    bool Load(const File& info,const char* h,const char* c) {
        auto* script=state.Get();
        bool result=terrain.LoadTerrain(input,info,script,task,h,c);
        Expect(lua_gettop(script)==0);
        return result;
    }
    void Blank(int width,int height) {
        Resources resources;
        terrain.SetEnvironment(resources,"old","old.dds");
        Check(terrain.CreateTerrain(width,height,state.Get(),resources));
        CWldTerrainRes::EnvironmentNames names;
        terrain.ListEnvironments(names);
        Check(names.size()==1 && names.front().first=="<default>");
        TextureRequest(names.front().second.c_str());
        Print(terrain.SunColor());
        Print(terrain.ShadowColor());
        Print(terrain.ParameterC4());
        Print(terrain.ParametersA());
        Print(terrain.ParametersB());
    }
    void Trace(bool ready) const {
        auto& map=terrain.Map();
        auto& heights=map.Heights();
        Print(heights.Width());Print(heights.Height());
        Print(Digest(heights.Data(),std::size_t(heights.Width())*heights.Height()*2));
        Print(Digest(map.Cells().data(),map.Cells().size()));
        Print(U(map.TypeCount()));
        Print(U(map.IsBlocking(0,0)));
        if (!ready) return;
        for (int i=1;i<=heights.LevelCount();++i) {
            const auto& s=heights.GetLevel(i);
            Print(Digest(s.ranges.data(),s.ranges.size()*4));
            Print(Digest(s.errors.data(),s.errors.size()*2));
        }
        Print(terrain.Sky().Bounds());
        Print(terrain.Sky().Elevation());
        const auto& texture=terrain.Sky().TexturePath();
        Print(Digest(texture.data(),texture.size()));
        Print(terrain.SunDirection());
        Print(map.WaterElevation());
        for (gpg::Vector3 p: {gpg::Vector3{.5f,810,.5f},{map.Width()*.33f,734,map.Height()*.41f}})
            Print(map.TraceSurfaceAt(p));
    }
};

static void Validate(lua_State* script) {
    Reader settings;
    Info(settings,1);
    File info(settings);
    std::int64_t ticks=0;
    U bytes=0;
    Check(!info.Load("info",ticks,bytes));
    Input input;
    CBackgroundTaskControl task;
    CWldTerrainRes terrain;
    Check(!terrain.LoadTerrain(input,info,script,task,"",""));
    for (U bad=2;bad<=6;++bad) {
        terrain.SetMap(std::make_unique<STIMap>(4,4));
        Collision(1,bad);
        Check(!terrain.LoadTerrain(input,info,script,task,"",collisionPath));
    }
    HeightMap backing(4,4);
    STIMap borrowed(backing);
    {
        CWldTerrainRes owner(borrowed);
        Collision(1);
        Check(owner.LoadTerrain(input,info,script,task,"",collisionPath));
        Check(&borrowed.Heights()!=&backing);
    }
    STIMap copied(borrowed);
    borrowed.SetGeometry(nullptr);
    Check(copied.TraceSurfaceAt({.5f,810,.5f})==1301.f);
    SBackgroundTaskState cancelled("worldload",{},nullptr);
    cancelled.mAbort=true;
    task.mState=&cancelled;
    opened=0;
    try {
        terrain.LoadTerrain(input,info,script,task,fieldPath,"");
        std::abort();
    } catch (const XBackgroundTaskAborted&) { Check(!opened); }
}
} // namespace worldload

int main(int argc,char** argv) {
    return worldload::Run<worldload::Native>(argc,argv);
}
