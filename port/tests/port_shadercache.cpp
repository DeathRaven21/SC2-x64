#include "../src/moho/ShaderCache.h"
#include "../src/moho/VirtualFileSystem.h"
#include "gpg/MemBufferStream.h"
#include "shadercache_fixture.h"

namespace cachetest {
using namespace Moho;
struct Library final : ShaderCache {
    void LoadPresets(const std::string& file) override { Preset(file.c_str()); }
    bool Compile(Variant& v,bool cache) override {
        cachetest::Compile(v.path.c_str(),v.technique.c_str(),cache);
        return false;
    }
    void Activate(Variant&) override { std::abort(); }
    void CheckCache() {
        Initialize(global);
        Load();
        Header(mGlobalDigest.data(),U(mVariants.size()));
        for (auto& v:mVariants) {
            Record(v.path.c_str(),v.technique.c_str(),v.flags,v.option,
                   v.digest.data(),U(v.defines.size()));
            for (auto& p:v.defines) { Name(p.first.c_str()); Name(p.second.c_str()); }
            for (auto* b:{v.vertexCode.get(),v.pixelCode.get()})
                if (b) Data(b->GetBufferPointer(),b->GetBufferSize());
                else Data(nullptr,0);
        }
    }
    void Truncation() {
        auto data=Make(2);
        for (U n=0;n<data.size();++n) {
            auto bytes=gpg::CopyMemBuffer(data.data(),n);
            gpg::MemBufferStream stream(bytes,n);
            Expect(!ReadCache(stream,n));
        }
        std::memset(data.data()+20,0xff,4);
        auto bytes=gpg::CopyMemBuffer(data.data(),U(data.size()));
        gpg::MemBufferStream stream(bytes,U(data.size()));
        Expect(!ReadCache(stream,U(data.size())));
    }
};
static void Exercise(const char* root) {
    DiskMappings names=real ? DiskMappings{{"gamedata/lua.scd","/"},{"gamedata/effects.scd","/"}}
                            : DiskMappings{{"effects","/effects"}};
    DISK_SetFileSystem(std::make_unique<CVFSImpl>(names,root));
    Library{}.CheckCache();
    DISK_SetFileSystem({});
}
} // namespace cachetest
#include "shadercache_script.inc"
int main(int argc,char** argv) {
    cachetest::Library{}.Truncation();
    return cachetest::Run(argc,argv);
}
