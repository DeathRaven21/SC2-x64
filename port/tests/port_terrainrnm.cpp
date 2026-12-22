#include "gpg/Bdf.h"
#include "../src/moho/Disk.h"
#include "../src/moho/TerrainRnm.h"
#include "../src/moho/TerrainSurface.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "terrainrnm_fixture.h"

namespace terrainrnm {
using namespace Moho;
struct Files final : CVirtualFileSystem {
    std::string Resolve(const char* name,DiskFileInfo* info) override {
        Check(!info);
        return Exists(name) ? "ok":"";
    }
    void Reset(const DiskMappings&,const char*) override { std::abort(); }
    void AddSearchPath(const char*,const std::string&,bool,const char*) override { std::abort(); }
    std::string ToVirtual(const char*) override { std::abort(); }
    bool GetInfo(const char*,DiskFileInfo*) override { std::abort(); }
    std::vector<std::string> List(const char*,const char*,bool) override { std::abort(); }
    std::vector<std::string> ListDirectories(const char*) override { std::abort(); }
};
struct Sheet final : ID3DTextureSheet {
    U id;
    explicit Sheet(U value) : id(value) {}
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { Upload(id);return {}; }
};
struct Resources final : ID3DDeviceResources {
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* name,ResourceWatcher* watcher,bool fallback) override {
        Check(!watcher && fallback);
        return std::make_shared<Sheet>(Request(name));
    }
};
struct Scene {
    std::unique_ptr<TerrainMesh> mesh;
    TerrainRenderData data;
    TerrainRnmSession& session;
    Scene(File& file,TerrainRnmSession& s) : mesh(TerrainMesh::Load(file)),session(s) {
        Check(bool(mesh));
        data.surfaces.resize(mesh->Chunks().size());
        U id=0;
        for (auto& surface:data.surfaces)
            for (auto& t:surface.textures) t=std::make_shared<Sheet>(++id);
        session.mesh=mesh.get();
        session.render=&data;
    }
    ~Scene() { session.mesh=nullptr;session.render=nullptr; }
    void Trace() const {
        for (const auto& surface:data.surfaces)
            for (const auto& t:surface.textures) Print(static_cast<const Sheet&>(*t).id);
    }
};
struct Host {
    Files files;
    Resources resources;
    TerrainRnmSession session{nullptr,nullptr,&files,&resources};
    LuaInitGroups groups;
    TerrainRnmLuaBindings binding{groups,session};
    ScriptState vm;
    Host() {
        auto& fn=*groups.user.First();
        Metadata(fn.Name(),fn.Category(),fn.Help());
        groups.user.Apply(vm.Get());
        Change("ChangeTerrainRNMSet()");
    }
    Scene Open(File& file) { return Scene(file,session); }
    void Change(const std::string& script) {
        Check(!vm.Run(script,"@rnm") && !lua_gettop(vm.Get()));
    }
};
} // namespace terrainrnm
int main(int argc,char** argv) { return terrainrnm::Run<terrainrnm::Host>(argc,argv); }
