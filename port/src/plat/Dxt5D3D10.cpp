#include "gpg/Dxt5.h"
#include "gpg/TextureFactory.h"

namespace gpg::gal {

namespace {
struct Release {
    void operator()(IUnknown* p) const { p->Release(); }
};
}

bool ReadDxt5D3D10(ID3D10Device* device,DecodeTexture10 load,const void* input,size_t size,
                    MemBuffer<char>& out,uint32_t& width,uint32_t& height) { // 0xbb1b80
    if (!input || !load) return false;
    ImageOptions10 options;
    ID3D10Resource* resource = nullptr;
    load(device,input,size,&options,nullptr,&resource);
    if (!resource) return false;
    ID3D10Texture2D* texture = nullptr;
    resource->QueryInterface(Texture2DIID,reinterpret_cast<void**>(&texture));
    resource->Release();
    if (!texture) return false;
    D3D10_TEXTURE2D_DESC desc{};
    texture->GetDesc(&desc);
    Dxt5Layout layout;
    if (!layout.Set(desc.Width,desc.Height)) {
        texture->Release();
        return false;
    }
    desc.Usage = D3D10_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D10_CPU_ACCESS_READ;
    ID3D10Texture2D* staging = nullptr;
    device->CreateTexture2D(&desc,nullptr,&staging);
    // Release the source before the staging resource, also on a failed map.
    std::unique_ptr<ID3D10Texture2D,Release> copy(staging), original(texture);
    if (!staging) return false;
    device->CopyResource(staging,texture);
    D3D10_MAPPED_TEXTURE2D mapped{};
    if (FAILED(staging->Map(0,D3D10_MAP_READ,0,&mapped))) return false;
    struct Unmap {
        ID3D10Texture2D* t;
        ~Unmap() { t->Unmap(0); }
    } unmap{staging};
    if (!CopyDxt5Rows(mapped.pData,mapped.RowPitch,layout,out)) return false;
    width = desc.Width;
    height = desc.Height;
    return true;
}

} // namespace gpg::gal
