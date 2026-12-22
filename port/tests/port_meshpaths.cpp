#include "meshpaths_fixture.h"
#include "MeshRenderer.h"
#include "UnitDraw.h"
#include "Disk.h"

namespace meshpaths {
using namespace Moho;
struct Files final : CVirtualFileSystem {
    void Reset(const DiskMappings&,const char*) override { std::abort(); }
    void AddSearchPath(const char*,const std::string&,bool,const char*) override { std::abort(); }
    std::string Resolve(const char* name,DiskFileInfo* info) override {
        Check(!info);
        return meshpaths::Resolve(name);
    }
    std::string ToVirtual(const char*) override { std::abort(); }
    bool GetInfo(const char*,DiskFileInfo*) override { std::abort(); }
    std::vector<std::string> List(const char*,const char*,bool) override { std::abort(); }
    std::vector<std::string> ListDirectories(const char*) override { std::abort(); }
};
struct Texture final : ID3DTextureSheet {
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
};
struct Native final : ID3DDeviceResources {
    unsigned index=0;
    Paths loaded;
    Native() { DISK_SetFileSystem(std::make_unique<Files>()); }
    ~Native() override { DISK_SetFileSystem({}); }
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* name,ResourceWatcher* watcher,bool fallback) override {
        Check(index<4 && !watcher && !fallback);
        loaded[index++]=name;
        return std::make_shared<Texture>();
    }
    Paths Set(const Paths& names,const char* directory) {
        auto& renderer=draw::MeshRenderer::Get();
        if (directory) {
            draw::UnitLighting lighting;
            index=0;
            Check(lighting.Load(*this,directory));
            Check(index==4 && loaded==renderer.Lighting());
        } else renderer.SetLighting(*DISK_GetFileSystem(),names);
        return renderer.Lighting();
    }
};
} // namespace meshpaths

int main(int argc,char** argv) { return meshpaths::Run<meshpaths::Native>(argc,argv); }
