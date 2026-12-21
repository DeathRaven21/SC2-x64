#include "gpg/TextureFactory.h"
#include "gpg/DeviceResources.h"
#include "gpg/Log.h"
#include <type_traits>

namespace gpg::gal {

static void WarnFormat(const TextureContext& c, int line, uint32_t input, uint32_t created) {
    LOG_Printf("**** WARNING! WARNING!\n");
    LOG_Printf("%s(%d) : Warning Msg: input file %s has format=0x%0x, but created format=0x%0x\n",
               R"(e:\work\rts_engine\rtm_sc2\code\src\libs\gpggal\DeviceD3D9.cpp)",
               line,c.name.c_str(),input,created);
    LOG_Printf("**** END WARNING! END WARNING!\n");
}

template<class T>
static void Describe9(TextureContext& c,T* texture,uint32_t type) {
    if (!texture) return;
    std::conditional_t<std::is_same_v<T,IDirect3DVolumeTexture9>,
                       D3DVOLUME_DESC,D3DSURFACE_DESC> desc{};
    texture->GetLevelDesc(0,&desc);
    c.type = type;
    c.levels = texture->GetLevelCount();
    c.format = TextureFormat9(desc.Format);
    c.width = desc.Width;
    c.height = desc.Height;
}

static IDirect3DBaseTexture9* LoadTexture9(IDirect3DDevice9* d,const TextureContext& source,
                                         TextureContext& c,const TextureCalls9& calls,D3DPOOL pool) {
    D3DXIMAGE_INFO info{};
    const void* data = source.bytes.mBegin;
    const UINT size = data ? UINT(source.bytes.Size()) : 0;
    calls.describe(data,size,&info);
    const auto format = D3DFORMAT(NativeFormat9(c.format));
    IDirect3DBaseTexture9* result = nullptr;
    switch (info.ResourceType) {
    case D3DRTYPE_TEXTURE: {
        IDirect3DTexture9* t = nullptr;
        const DWORD mipFilter = ((c.skipLevels & 31u)<<26) | D3DX_FILTER_BOX;
        calls.load(d,data,size,c.width ? c.width : D3DX_DEFAULT_NONPOW2,
                   c.height ? c.height : D3DX_DEFAULT_NONPOW2,info.MipLevels,0,format,
                   pool,D3DX_DEFAULT,mipFilter,0,nullptr,nullptr,&t);
        if (!t) {
            if (uint32_t(info.Format==D3DFMT_UNKNOWN)!=uint32_t(format))
                WarnFormat(c,0x294,info.Format,format);
            return nullptr;
        }
        Describe9(c,t,1);
        result = t;
        break;
    }
    case D3DRTYPE_CUBETEXTURE: {
        IDirect3DCubeTexture9* t = nullptr;
        calls.loadCube(d,data,size,c.width ? c.width : D3DX_DEFAULT,info.MipLevels,0,format,
                       pool,D3DX_DEFAULT,D3DX_DEFAULT,0,nullptr,nullptr,&t);
        Describe9(c,t,2);
        result = t;
        break;
    }
    case D3DRTYPE_VOLUMETEXTURE: {
        IDirect3DVolumeTexture9* t = nullptr;
        calls.loadVolume(d,data,size,D3DX_DEFAULT,D3DX_DEFAULT,D3DX_DEFAULT,info.MipLevels,0,format,
                         pool,D3DX_DEFAULT,D3DX_DEFAULT,0,nullptr,nullptr,&t);
        Describe9(c,t,3);
        result = t;
        break;
    }
    default: break;
    }
    uint32_t created = NativeFormat9(c.format);
    if (info.Format!=created) WarnFormat(c,0x2ef,info.Format,created);
    return result;
}

std::shared_ptr<TextureD3D9> CreateTexture9(std::shared_ptr<DeviceResources9> resources,
                                           IDirect3DDevice9* device,const TextureContext& source,
                                           TextureCalls9 calls) { // 0xb9bdd0
    TextureContext c = source;
    c.bytes = {};
    const auto staticPool = resources && resources->extended ? D3DPOOL_DEFAULT : D3DPOOL_MANAGED;
    IDirect3DBaseTexture9* texture = nullptr;
    if (c.source==1) {
        texture = LoadTexture9(device,source,c,calls,staticPool);
    } else if (c.source==2) {
        // D3D9Ex has no managed pool. Blank, single-level sheets such as
        // the UI atlas are populated by LockRect after creation, so the
        // default-pool replacement must support CPU uploads.
        const bool lockableSheet=staticPool==D3DPOOL_DEFAULT && c.usage==1 && c.levels==1;
        DWORD usage = c.usage==2 || lockableSheet ? D3DUSAGE_DYNAMIC : 0;
        D3DPOOL pool = c.usage==2 ? D3DPOOL_DEFAULT : staticPool;
        if (c.usage==3) pool = D3DPOOL_SYSTEMMEM;
        if (!c.levels && c.usage!=2) usage |= D3DUSAGE_AUTOGENMIPMAP;
        IDirect3DTexture9* t = nullptr;
        calls.create(device,c.width,c.height,c.levels,usage,D3DFORMAT(NativeFormat9(c.format)),pool,&t);
        Describe9(c,t,1);
        texture = t;
    }
    try {
        return std::make_shared<TextureD3D9>(std::move(resources),device,c,texture);
    } catch (...) {
        if (texture) texture->Release();
        throw;
    }
}

std::shared_ptr<TextureD3D10> CreateTexture10(ID3D10Device* device,const TextureContext& c,
                                             DecodeTexture10 load) { // 0xbb0c20
    ID3D10Texture2D* texture = nullptr;
    ID3D10ShaderResourceView* view = nullptr;
    if (c.source==1 && load) {
        ID3D10Resource* resource = nullptr;
        load(device,c.bytes.mBegin,c.bytes.mBegin ? c.bytes.Size() : 0,nullptr,nullptr,&resource);
        if (resource) {
            resource->QueryInterface(Texture2DIID,reinterpret_cast<void**>(&texture));
            resource->Release();
        }
    } else if (c.source==2) {
        D3D10_TEXTURE2D_DESC desc{};
        desc.Width = c.width;
        desc.Height = c.height;
        desc.MipLevels = c.levels ? c.levels : 1;
        desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT(NativeFormat10(c.format));
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D10_USAGE_DYNAMIC;
        desc.BindFlags = D3D10_BIND_SHADER_RESOURCE;
        desc.CPUAccessFlags = D3D10_CPU_ACCESS_WRITE;
        device->CreateTexture2D(&desc,nullptr,&texture);
    }
    if (texture) {
        D3D10_TEXTURE2D_DESC desc{};
        texture->GetDesc(&desc);
        D3D10_SHADER_RESOURCE_VIEW_DESC srv{};
        srv.Format = desc.Format;
        if (desc.MiscFlags==D3D10_RESOURCE_MISC_TEXTURECUBE) {
            srv.ViewDimension = D3D10_SRV_DIMENSION_TEXTURECUBE;
            srv.TextureCube.MipLevels = desc.MipLevels;
        } else {
            srv.ViewDimension = D3D10_SRV_DIMENSION_TEXTURE2D;
            srv.Texture2D.MipLevels = desc.MipLevels;
        }
        device->CreateShaderResourceView(texture,&srv,&view);
    }
    try {
        return std::make_shared<TextureD3D10>(device,c,texture,view);
    } catch (...) {
        if (texture) texture->Release();
        if (view) view->Release();
        throw;
    }
}

} // namespace gpg::gal
