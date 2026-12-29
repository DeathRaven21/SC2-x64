#pragma once
// Native, opt-in renderer integration test. No game process or live preferences.
#include "../src/moho/D3DDeviceResources.h"
#include "../src/moho/D3DShaderLibrary.h"
#include "../src/moho/DiskBdf.h"
#include "../src/moho/ResourceManager.h"
#include "../src/moho/TerrainView.h"
#include "../src/moho/CameraStartup.h"
#include "../src/moho/VirtualFileSystem.h"
#include "../src/moho/WldTerrainRes.h"
#include "gpg/DeviceD3D9.h"
#include "gpg/DeviceD3D10.h"
#include "gpg/TextureD3D.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <set>
#include <stdexcept>

namespace terrainframe {
using namespace Moho;
namespace gal=gpg::gal;

inline void Require(bool condition,const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

inline std::string Resolve(const std::string& path) {
    auto key=DISK_GetFileSystem()->Resolve(path.c_str());
    Require(!key.empty(),"Missing archive entry "+path);
    return key;
}

struct Archive {
    Archive(const char* root,const char* shaders) {
        DiskMappings paths{{"maps.scd","/"},{"textures.scd","/"},{"z_diff1.scd","/"},
                           {"units.scd","/"},{"props.scd","/"},{"env.scd","/"},
                           {"z_dlc1.scd","/"},{"z_dlc1_map_shared.scd","/"}};
        auto fs=std::make_unique<CVFSImpl>(paths,root);
        fs->AddSearchPath(shaders,"/",false);
        DISK_SetFileSystem(std::move(fs));
    }
    ~Archive() { DISK_SetFileSystem({}); }
};

struct World {
    std::unique_ptr<STIMap> map;
    std::unique_ptr<CWldTerrainRes> environment;
    std::unique_ptr<TerrainMesh> terrain;
    std::vector<std::string> paths;

    using ReadInfo=std::function<void(const gpg::Bdf&)>;
    explicit World(const std::string& name,const ReadInfo& info={}) {
        const auto prefix="/maps/"+name+"/"+name+".";
        BasicBDFLoadInterface io;
        gpg::Bdf file(io);
        auto read=[&](const char* suffix) {
            auto key=Resolve(prefix+suffix+".bdf");
            file.Unload();
            auto rc=DISK_LoadBdf(file,key.c_str());
            Require(rc==gpg::Bdf::Ok,"Failed to read "+key+" ("+gpg::Bdf::ErrorName(rc)+")");
        };
        read("hfield");
        map=STIMap::FromHeightField(file);
        Require(bool(map),"Height field");
        read("info");
        environment=std::make_unique<CWldTerrainRes>(*map);
        Require(environment->ReadInfo(file),"Environment");
        if (info) info(file);
        read("terrain");
        terrain=TerrainMesh::Load(file,&paths);
        Require(bool(terrain),"Terrain mesh");
        std::printf("%s %d x %d water %d chunks %zu vertices %zu indices %zu\n",
            name.c_str(),map->Width(),map->Height(),map->HasWater(),terrain->Chunks().size(),
            terrain->Vertices().size(),terrain->Indices().size());
    }
    void Inspect() const {
        auto cache=DISK_ReadFile(Resolve("/effects/shader_cache.win.scr").c_str());
        Require(cache.Size()>32 && cache.mBegin[0]==8,"Shader cache");
        std::set<std::string> keys;
        size_t bytes=0;
        std::set<std::string> missing;
        for (auto& name:paths) {
            auto key=DISK_GetFileSystem()->Resolve(name.c_str());
            if (key.empty()) {
                if (missing.insert(name).second) std::printf("Fallback '%s'\n",name.c_str());
                key=Resolve("/textures/engine/b_fails_to_load.dds");
            }
            if (!keys.insert(key).second) continue;
            auto image=DISK_ReadFile(key.c_str());
            Require(image.Size()>128 && !std::memcmp(image.mBegin,"DDS ",4),"Invalid DDS "+name);
            bytes+=image.Size();
        }
        std::printf("%zu texture requests, %zu unique DDS, %zu bytes\n",paths.size(),keys.size(),bytes);
    }
};
// Set once before creating the device. Standalone and hidden fixtures
// retain their original dimensions unless a player window requests a size.
inline unsigned width=1280,height=720;
constexpr unsigned backdrop=0xff263342;

struct Display {
    // Existing tests use a private, hidden window. A test may instead
    // transfer ownership of its own window for input and presentation.
    Display()=default;
    explicit Display(HWND owned):window(owned) {}
    Display(const Display&)=delete;
    Display& operator=(const Display&)=delete;
    HWND window=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,L"STATIC",L"Terrain test",
        WS_POPUP,0,0,width,height,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    ~Display() {
        gal::Device::Destroy();
        if (window) DestroyWindow(window);
    }
    gal::DeviceD3D9& Open() {
        Require(window!=nullptr,"Render window");
        gal::DeviceContext ctx(gal::DeviceContext::D3D9);
        ctx.vsync=false;
        ctx.AddHead({window,window,false,{width,height,0}});
        auto* result=TryOpen(ctx);
        Require(result!=nullptr,"Direct3D 9 device");
        return *result;
    }
    // The PC startup path can retry a rejected display mode. Return
    // control before any scene, output or effect owns device resources.
    gal::DeviceD3D9* TryOpen(const gal::DeviceContext& ctx) {
        auto* display=dynamic_cast<gal::DeviceD3D9*>(gal::Device::Create(ctx));
        if (display && !display->Native()) {
            std::printf("Direct3D 9 unavailable, trying Direct3D 9Ex\n");
            gal::DeviceCalls9 extended;
            extended.create=gal::DeviceCalls9::CreateExtended;
            display=dynamic_cast<gal::DeviceD3D9*>(gal::Device::Create(ctx,extended,{}));
        }
        if (!display) return nullptr;
        for (auto& line:display->GetDiagnostics()) std::printf("%s\n",line.c_str());
        if (!display->Native()) return nullptr;
        display->SetOutput(display->GetHeadOutput(0));
        return display;
    }
};

struct Library : CD3DShaderLibrary {
    Library():CD3DShaderLibrary("/effects/global_constants.hlsl") {
        Load();
        Require(mVariants.size()==6112,"Shipped shader permutations");
        SetGlobalDefine("SHADOW_QUALITY","0",{"Terrain","Unit","Water"});
        SetGlobalDefine("WATER_QUALITY","1",{"Water"});
        SetAnisotropicFiltering(4);
    }
    void Verify() const {
        Require(!mPrograms.empty(),"No programs were selected");
        for (auto& p:mPrograms) {
            Require(p.variant>=0 && size_t(p.variant)<mVariants.size(),"Missing variant "+p.technique);
            auto& v=mVariants[p.variant];
            Require(v.pixel && v.vertex && p.render,"Unavailable program or state "+p.state);
        }
        std::printf("Programs %zu additional permutations %zu\n",mPrograms.size(),mVariants.size()-6112);
    }
};

struct Textures {
    ResourceManager manager;
    CD3DDeviceResources resources;
    std::vector<std::shared_ptr<ID3DTextureSheet>> keep;
    explicit Textures(const World& world,bool upload):resources(Options()) {
        resources.RegisterTextureFactories();
        manager.Initialize();
        for (auto& name:world.paths) {
            auto file=resources.LoadTexture(name.c_str(),nullptr,true);
            if (DISK_GetFileSystem()->Resolve(name.c_str()).empty()) {
                auto fallback=resources.LoadTexture("/textures/engine/b_fails_to_load.dds",nullptr,false);
                Require(file==fallback,"Fallback texture "+name);
            }
            Require(file!=nullptr,"Texture load "+name);
            if (upload) {
                auto tex=std::dynamic_pointer_cast<gal::TextureD3D9>(file->GetTexture());
                Require(tex && tex->Native(),"Texture upload "+name);
            }
            keep.push_back(std::move(file));
        }
    }
private:
    D3DResourceCalls Options() {
        D3DResourceCalls c;
        c.resources=&manager;
        return c;
    }
};

using Snapshot=std::vector<uint32_t>;
struct CaptureInterrupted : std::runtime_error {
    CaptureInterrupted() : std::runtime_error("Display lost while reading a frame") {}
};
inline Snapshot Readback(gal::DeviceD3D9& renderer,const std::shared_ptr<gal::RenderTarget>& target,const char* path) {
    auto* device=renderer.Native();
    auto* native=dynamic_cast<gal::RenderTargetD3D9*>(target.get());
    Require(native && native->Surface(),"Readback source");
    D3DSURFACE_DESC desc{};
    Require(SUCCEEDED(native->Surface()->GetDesc(&desc)),"Render surface description");
    Require(desc.Width==width && desc.Height==height &&
            (desc.Format==D3DFMT_X8R8G8B8 || desc.Format==D3DFMT_A8R8G8B8),
            "Readback expects RGB at "+std::to_string(width)+"x"+std::to_string(height)+
            ", got "+std::to_string(desc.Width)+"x"+
            std::to_string(desc.Height)+" format "+std::to_string(desc.Format)+
            " samples "+std::to_string(desc.MultiSampleType));
    IDirect3DSurface9* surface=nullptr;
    auto rc=device->CreateOffscreenPlainSurface(width,height,desc.Format,D3DPOOL_SYSTEMMEM,&surface,nullptr);
    Require(SUCCEEDED(rc) && surface,"Create readback surface");
    std::shared_ptr<IDirect3DSurface9> pixels(surface,[](auto* p){p->Release();});
    auto* source=native->Surface();
    std::shared_ptr<IDirect3DSurface9> resolved;
    if (desc.MultiSampleType!=D3DMULTISAMPLE_NONE) {
        IDirect3DSurface9* single=nullptr;
        Require(SUCCEEDED(device->CreateRenderTarget(width,height,desc.Format,D3DMULTISAMPLE_NONE,
                0,FALSE,&single,nullptr)) && single,"Create single-sample readback target");
        resolved.reset(single,[](auto* p){p->Release();});
        Require(SUCCEEDED(device->StretchRect(source,nullptr,single,nullptr,D3DTEXF_NONE)),
                "Resolve multisampled frame");
        source=single;
    }
    rc=device->GetRenderTargetData(source,surface);
    if (FAILED(rc) && renderer.Test()!=gal::DeviceStatus::Ready) throw CaptureInterrupted();
    Require(SUCCEEDED(rc),"Read frame");
    Snapshot frame(width*height);
    // Full RGB keeps distinct shades on fog-heavy maps such as SC2_CA_U03.
    std::vector<bool> seen(1u<<24);
    D3DLOCKED_RECT lock{};
    Require(SUCCEEDED(surface->LockRect(&lock,nullptr,D3DLOCK_READONLY)),"Map readback");
    unsigned covered=0,colors=0;
    for (unsigned y=0;y<height;++y) {
        auto* row=reinterpret_cast<const uint32_t*>(static_cast<unsigned char*>(lock.pBits)+y*lock.Pitch);
        for (unsigned x=0;x<width;++x) {
            unsigned v=row[x]&0xffffff;
            frame[width*y+x]=v;
            if (v==(backdrop&0xffffff)) continue;
            ++covered;
            if (!seen[v]) { ++colors; seen[v]=true; }
        }
    }
    surface->UnlockRect();
    std::printf("Rendered %ux%u coverage %u colors %u\n",width,height,covered,colors);
    if (path) Require(SUCCEEDED(D3DXSaveSurfaceToFileA(path,D3DXIFF_PNG,surface,nullptr,nullptr)),"Save PNG");
    Require(covered>width*height/4 && colors>512,"Insufficient rendered terrain");
    return frame;
}
} // namespace terrainframe