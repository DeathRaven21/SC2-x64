#include "WldSessionBoot.h"
#include "WldMap.h"
#include "WldTerrainRes.h"
#include "CategoryLua.h"
#include "D3DResources.h"
#include "DiskBootstrap.h"
#include <thread>
#include <chrono>
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "wldboot_fixture.h"

namespace wldboot {
using namespace Moho;
static SBackgroundTaskState* cancelling;
static void EvictAndCancel(const char* path) {
    Evict(path);
    std::lock_guard lock(cancelling->mMutex);
    cancelling->mAbort=true;
}
struct Native : ID3DDeviceResources {
    Input input;
    LuaInitGroups groups;
    CategoryLuaBindings categories{groups};
    CDiskWatchHost watch;
    explicit Native(const char* dir) {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        for (auto* path:{"/lua","/lua/common","/maps"})
            DISK_GetFileSystem()->AddSearchPath(dir,path,true);
    }
    ~Native() { DISK_SetFileSystem({}); }
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*,ResourceWatcher*,bool) override {
        std::abort();
    }
    std::shared_ptr<DeferredResource> RequestTexture(const char* name) override {
        Texture(name);
        return {};
    }
    void Run(const char* path,const std::string& mods,U trial) {
        WldSessionBoot boot{groups};
        boot.rules.watch=&watch;
        boot.rules.evict=Evict;
        boot.resources=this;
        boot.reader=&input;
        boot.preload=Preload;
        boot.wait=[](unsigned ms) { Verify(ms==33); std::this_thread::yield(); };
        bool loaded=false;
        CWldSessionLoaderImpl loader([&](const std::string& path,const std::string& mods,
                                        CBackgroundTaskControl& task,WldSessionLoad& result) {
            return loaded=boot(path,mods,task,result);
        },trial%3!=2);
        PrefetchSessionBinding prefetch(groups,loader);
        loader.Request(path,mods);
        loader.Update();
        auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(20);
        while (!loader.Ready()) {
            Verify(std::chrono::steady_clock::now()<deadline);
            std::this_thread::yield();
            loader.Update();
        }
        auto& out=loader.Selected()->result;
        auto& map=out.map;
        Verify(out.script && out.rules && loaded==bool(map));
        auto& attached=out.rules->AttachedStates();
        Verify(attached.size()==1 && attached.front().state==out.script->Get());
        Verify(!out.script->Run(check,"@wldboot"));
        Verify(!out.script->Run(trial%3==2?"assert(shadow=='mods/')":"assert(not shadow)","@mods"));
        std::shared_ptr<CWldTerrainRes> terrain;
        if (map) terrain=map->mTerrain;
        Trace(loaded,terrain?U(terrain->Map().TypeCount()):0,
              map?U(map->mProps->mProps.size()):0,map?U(map->mHandles.size()):0);
        if (trial&1) {
            auto result=loader.Take();
            result=WldSessionLoad{};
        }
        loader.Shutdown();
        if (terrain) {
            auto* type=terrain->Map().TerrainDefinition(0);
            Verify(type && !type->State());
        }
        Verify(watch.Empty());
        if (trial%17==0) {
            // Abort after launching the terrain child and creating rules.
            // Both auxiliary workers must finish before their memory is released.
            SBackgroundTaskState state("cancel",{},nullptr);
            state.mStatus=BackgroundStatus::Running;
            CBackgroundTaskControl control{&state};
            cancelling=&state;
            boot.rules.evict=EvictAndCancel;
            boot.resources=nullptr;
            WldSessionLoad result;
            try {
                boot(path,mods,control,result);
                std::abort();
            } catch (const XBackgroundTaskAborted&) {
                Verify(result.rules && result.script && !result.map);
                Verify(result.rules->AttachedStates().empty());
            }
            cancelling=nullptr;
            result=WldSessionLoad{};
            Verify(watch.Empty());
        }
    }
};
} // namespace wldboot

int main(int argc,char** argv) { return wldboot::Run<wldboot::Native>(argc,argv); }
