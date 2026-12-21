#include "gpg/DeviceCaps9.h"
#include "gpg/RenderTargets.h"
#include "gpg/TextureD3D.h"
#include <cstring>

namespace gpg::gal {

static void Samples9(IDirect3D9* api, UINT i, Head& head) {
    D3DADAPTER_IDENTIFIER9 id{};
    api->GetAdapterIdentifier(0,0,&id); // 0xb9e29f always tests adapter zero.
    head.samples.clear();
    auto probe = [&](UINT n,DWORD* levels) {
        return api->CheckDeviceMultiSampleType(i,D3DDEVTYPE_HAL,D3DFMT_A8R8G8B8,
                                               !head.fullscreen,D3DMULTISAMPLE_TYPE(n),levels);
    };
    if (id.VendorId==0x10de) { // 0xb9e329
        const SampleMode candidates[]{
            {2,0,"2"},{4,0,"4"},{4,2,"8"},{8,0,"8Q"},{4,4,"16"},{8,2,"16Q"}
        };
        for (const auto& mode : candidates) {
            DWORD levels = 0;
            if (FAILED(probe(mode.type,&levels))) continue;
            if (int32_t(levels)>int32_t(mode.quality)) {
                head.samples.push_back(mode);
            } else if (mode.type==4 && mode.quality==4 && SUCCEEDED(probe(16,nullptr))) {
                head.samples.push_back({16,0,"16"});
            }
        }
    } else { // 0xb9e8cd
        for (UINT n=2; n<=16; ++n)
            if (SUCCEEDED(probe(n,nullptr))) head.samples.push_back({n,0,std::to_string(n)});
    }
}

static bool Instancing9(IDirect3D9* api, IDirect3DDevice9* d, const Adapters9& adapters,
                        UINT index, const D3DCAPS9& caps) { // 0xb9ed50
    if (caps.VertexShaderVersion>=D3DVS_VERSION(3,0)) return true;
    constexpr DWORD code = MAKEFOURCC('I','N','S','T');
    if (SUCCEEDED(api->CheckDeviceFormat(index,D3DDEVTYPE_HAL,D3DFMT_X8R8G8B8,
                                         0,D3DRTYPE_SURFACE,D3DFORMAT(code))))
        return SUCCEEDED(d->SetRenderState(D3DRS_POINTSIZE,code));
    if (index>=adapters.size() || adapters[index].vendorId!=0x8086) return false;
    const auto id = adapters[index].deviceId;
    return id==0x2982 || id==0x29a2 || id==0x2a02;
}

template<size_t N>
static uint32_t Profile(const char* const (&table)[N], const char* name) { // 0xba2d60
    if (name) {
        for (uint32_t i=0; i<N; ++i)
            if (std::strcmp(table[i],name)==0) return i;
    }
    return N-1;
}

DeviceContext QueryDeviceCaps9(IDirect3D9* api, IDirect3DDevice9* d, const Adapters9& adapters,
                               const DeviceContext& requested, Diagnostics& messages, ProfileCalls9 profiles) {
    DeviceContext c; // 0xb9ded0
    c = requested;
    if (c.heads.size()>adapters.size())
        messages.emplace_back("<LOC GAL0002>Requested display count exceeds those available.");
    for (UINT i=0; i<c.heads.size() && i<adapters.size(); ++i) {
        auto& h = c.heads[i];
        const auto& a = adapters[i];
        h.deviceId = a.deviceId;
        h.vendorId = a.vendorId;
        h.modes = a.modes;
        auto formats = [&](std::vector<uint32_t>& list, uint32_t end, DWORD usage,
                           uint32_t (*format)(uint32_t)) {
            list.clear();
            for (uint32_t f=1; f<end; ++f) {
                if (api->CheckDeviceFormat(i,D3DDEVTYPE_HAL,D3DFMT_X8R8G8B8,usage,
                                           D3DRTYPE_TEXTURE,D3DFORMAT(format(f)))==S_OK)
                    list.push_back(f);
            }
        };
        formats(h.targetFormats,11,D3DUSAGE_RENDERTARGET,TargetFormat9);
        formats(h.depthFormats,8,D3DUSAGE_DEPTHSTENCIL,DepthFormat9);
        formats(h.textureFormats,20,0,NativeFormat9);
        Samples9(api,i,h);
    }

    D3DCAPS9 caps{};
    if (FAILED(d->GetDeviceCaps(&caps)))
        messages.emplace_back("<LOC GAL0005>Unable to retreive video capabilities.");
    c.supportsInstancing = Instancing9(api,d,adapters,c.adapter,caps);
    if (c.option08 && !c.supportsInstancing)
        messages.emplace_back("<LOC GAL0007>Hardware based instancing required.");
    constexpr DWORD half = D3DDTCAPS_FLOAT16_2 | D3DDTCAPS_FLOAT16_4;
    c.supportsFloat16 = (caps.DeclTypes&half)==half;
    // These two GAL fields take the primitive and vertex limits at +0xb4/+0xb8.
    c.maxPrimitiveCount = caps.MaxPrimitiveCount;
    c.maxVertexIndex = caps.MaxVertexIndex;
    if (c.option08) {
        constexpr auto error = "<LOC GAL0006>Minimum Vertex and Pixel Shader version 3.0 required.";
        if (caps.VertexShaderVersion<D3DVS_VERSION(3,0)) messages.emplace_back(error);
        if (caps.PixelShaderVersion<D3DPS_VERSION(3,0)) messages.emplace_back(error);
    }
    static constexpr const char* vertex[]{"undefined","vs_1_1","vs_2_0","vs_2_a","vs_3_0"};
    static constexpr const char* pixel[]{"undefined","ps_1_1","ps_1_2","ps_1_3","ps_1_4",
                                        "ps_2_0","ps_2_a","ps_2_b","ps_3_0"};
    c.vertexProfile = Profile(vertex,profiles.vertex(d));
    c.pixelProfile = Profile(pixel,profiles.pixel(d));
    return c;
}

} // namespace gpg::gal
