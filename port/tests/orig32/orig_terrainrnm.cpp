#include "bvser.h"
#include "script_state.h"
#include "terrain_surface.h"
#include "../terrainrnm_fixture.h"

namespace terrainrnm {
using bvser32::Word;
using stats32::Text;
using terraingpu::Material;
using terraingpu::Sheet;
using terraingpu::Shared;
using terraingpu::Address;
static U target;
static U __thiscall Terrain(void*) { return target; }
static void __cdecl Ready() {}
static Text* __thiscall Resolve(void*,Text* result,const char* name,U info) {
    Check(!info);
    *result={};
    result->capacity=15;
    if (Exists(name)) {
        std::strcpy(result->small,"ok");
        result->size=2;
    }
    return result;
}
static Shared* __thiscall Load(void*,Shared* result,const char* name,U watcher,U fallback) {
    Check(!watcher && (fallback&255));
    terraingpu::sheets.push_back({terraingpu::sheet,Request(name)});
    *result={&terraingpu::sheets.back(),nullptr};
    return result;
}
static Shared* __thiscall UploadSheet(Sheet* self,Shared* result) {
    Upload(self->id);
    *result={self,nullptr};
    return result;
}
struct Scene {
    terrainview::Asset asset;
    Material* surfaces;
    explicit Scene(File& file) : asset(file),surfaces(reinterpret_cast<Material*>(asset.instance[2])) {
        terraingpu::sheets.clear();
        for (U i=0;i<asset.count;++i) for (U j=0;j<16;++j) {
            terraingpu::sheets.push_back({terraingpu::sheet,1+16*i+j});
            surfaces[i].textures[j]={&terraingpu::sheets.back(),nullptr};
        }
        target=P(asset.instance);
        Word(0x18ca63c)=target;
    }
    ~Scene() { target=Word(0x18ca63c)=0; }
    void Trace() const {
        for (U i=0;i<asset.count;++i)
            for (const auto& t:surfaces[i].textures) Print(t.sheet->id);
    }
};
struct Host {
    script32::State vm;
    U viewport[0x38/4]{},methods[57]{},renderer=P(methods);
    U disk[0x5c/4]{},vfs[4]{},fs=P(vfs);
    Host() {
        Call(0x1066560);
        Call(0x108e040);
        U form=Word(0x1528298);
        auto text=[&](U offset) { return reinterpret_cast<const char*>(Word(form+offset)); };
        Metadata(text(4),text(8),text(12));
        Call(0x500e80,{0x1528294,0,0,0,0,P(vm.wrapper)});
        Word(0x18ca63c)=0;
        Change("ChangeTerrainRNMSet()");
        Word(0x18ca5c0)=P(viewport);
        viewport[0x34/4]=P(&renderer);
        methods[0xe0/4]=Address(Terrain);
        HookJump(0x47b920,reinterpret_cast<void*>(Ready));
        Word(0x18ca488)=P(disk);
        disk[0x58/4]=P(&fs);
        vfs[3]=Address(Resolve);
        terraingpu::Install();
        *reinterpret_cast<unsigned char*>(0x1937314)=1;
        terraingpu::pool[10]=Address(Load);
        terraingpu::sheet[5]=Address(UploadSheet);
    }
    ~Host() { Word(0x18ca5c0)=Word(0x18ca488)=0; }
    Scene Open(File& file) { return Scene(file); }
    void Change(const std::string& script) {
        Check(!vm.Run(script.c_str(),"@rnm") && !vm.Top());
    }
};
} // namespace terrainrnm

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    if (!OrigTlsBlock()) return 3;
    SetImport(0x10c5464,reinterpret_cast<void*>(Counter));
    SetImport(0x10c5468,reinterpret_cast<void*>(Frequency));
    for (unsigned f:{0x1097ec0,0x1098040,0x1098090,0x1098220}) Call(f);
    return terrainrnm::Run<terrainrnm::Host>(argc,argv);
}
