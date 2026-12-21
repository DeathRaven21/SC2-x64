#include "../src/moho/D3DShaderLibrary.h"
#include "../src/moho/VirtualFileSystem.h"
#include "shaderbuild_fixture.h"

namespace shaderbuild {
using namespace Moho;

struct Library final : CD3DShaderLibrary {
    Library() : CD3DShaderLibrary(nullptr) { Initialize(global); }
    IDirect3DDevice9* Device() const override { return reinterpret_cast<IDirect3DDevice9*>(&device); }
    void Check() {
        if (archives) Load();
        else Requests([&](const Defines& defs,const char* state) {
            return GetProgram(path,"Main",defs,state,0x4000+n,n&1,false);
        });
        auto preset=[&](const auto& map,bool sampler) {
            Number(U(map.size()));
            for (const auto& [key,states]:map)
                Preset(key.c_str(),states.data(),states.data()+states.size(),sampler);
        };
        preset(mPresets.samplers,true);
        preset(mPresets.renderStates,false);
        auto slots=[&](const auto& map,bool pixel) {
            Number(U(map.size()));
            for (const auto& [key,ids]:map)
                Sampler(key.c_str(),ids.data(),ids.data()+ids.size(),pixel);
        };
        Number(U(mVariants.size()));
        for (auto& v:mVariants) {
            if (archives && v.vertexCode && !v.vertex && v.pixelCode && !v.pixel) Activate(v);
            Name(v.path.c_str());
            Name(v.technique.c_str());
            std::fwrite(v.digest.data(),1,16,stdout);
            Code(v.vertexCode.get(),!!v.vertex);
            Code(v.pixelCode.get(),!!v.pixel);
            slots(v.layout.vertexSamplers,false);
            slots(v.layout.pixelSamplers,true);
        }
        Number(U(mConstants.vertex.size()));
        Number(U(mConstants.pixel.size()));
        for (const auto& c:mConstants.entries) Constant(c->index,c->desc,c->table,c->handle);
        static_assert(unsigned(ShaderSemantic::Count)==semantics);
        for (auto& pair:mConstants.slots) Pair(pair.vertex,pair.pixel);
        if (archives)
            std::fprintf(stderr,"pairs=%zu vertex=%zu pixel=%zu samplerPresets=%zu renderPresets=%zu\n",
                mVariants.size(),mConstants.vertex.size(),mConstants.pixel.size(),
                mPresets.samplers.size(),mPresets.renderStates.size());
    }
};
static void Exercise(const char* root) {
    DiskMappings paths=archives ? DiskMappings{{"effects.scd","/"}} : DiskMappings{{"effects","/effects"}};
    DISK_SetFileSystem(std::make_unique<CVFSImpl>(paths,root));
    Library{}.Check();
    DISK_SetFileSystem({});
}
} // namespace shaderbuild
#include "shaderbuild_script.inc"
int main(int argc,char** argv) { return shaderbuild::Run(argc,argv); }
