#include "gpg/TextureD3D.h"
#include "gpg/DeviceD3D9.h"
#include "gpg/DeviceD3D10.h"
#include <windows.h>
#include <d3d9.h>
#include <d3d10.h>

namespace gpg::gal {

void TextureD3D9::ToDDS(MemBuffer<char>& out) const {
    if (auto* d = dynamic_cast<DeviceD3D9*>(Device::GetInstance()))
        d->Export().ToDDS(SurfaceTexture(),out);
}
void TextureD3D10::ToDDS(MemBuffer<char>& out) const {
    if (auto* d = dynamic_cast<DeviceD3D10*>(Device::GetInstance())) {
        const auto& e = d->Export();
        if (texture_ && e.create && e.memory) e.ToDDS(texture_,out);
    }
}

struct FormatPair { uint32_t driver, gal; };
// 0x133d4c0 and 0x133cd98, omitting entries that map to the default.
static constexpr FormatPair formats9[]{
    {20,1},{21,2},{22,3},{23,4},{28,5},{50,6},{51,7},
    {D3DFMT_DXT1,8},{D3DFMT_DXT2,9},{D3DFMT_DXT3,10},{D3DFMT_DXT4,11},{D3DFMT_DXT5,12},
    {111,13},{112,14},{113,15},{114,16},{115,17},{116,18}
};
static constexpr FormatPair formats10[]{
    {2,18},{10,15},{16,17},{28,2},{30,2},{34,14},{41,16},{49,7},
    {54,13},{61,6},{65,5},{71,8},{74,9},{77,12},{85,4}
};
template<size_t N>
static uint32_t Lookup(const FormatPair (&list)[N],uint32_t code,bool reverse) {
    for (auto pair : list) {
        if (reverse && pair.gal==code) return pair.driver;
        if (!reverse && pair.driver==code) return pair.gal;
    }
    return reverse ? 0 : 20;
}
uint32_t TextureFormat9(uint32_t v) { return Lookup(formats9,v,false); }   // 0xbaba50
uint32_t NativeFormat9(uint32_t v) { return Lookup(formats9,v,true); }     // 0xbaba70
uint32_t TextureFormat10(uint32_t v) { return Lookup(formats10,v,false); } // 0xbb8710
uint32_t NativeFormat10(uint32_t v) { return Lookup(formats10,v,true); }   // 0xbb8730

TextureD3D9::TextureD3D9(std::shared_ptr<DeviceResources9> resources, IDirect3DDevice9* d,
                         const TextureContext& c,IDirect3DBaseTexture9* t) // 0xbab350, 0xbab750
    : TextureAccess9(c,d,t), resources_(std::move(resources)) {
    if (resources_) resources_->DrainTextures();
    context_.bytes = {};
}
TextureD3D9::~TextureD3D9() { Reset(); } // 0xbab330, 0xbab3e0
void TextureD3D9::Reset() { // 0xbab7a0
    const bool local = !resources_ || resources_->OnDeviceThread();
    if (local && locked_) Unlock(level_);
    if (texture_ && context_.type>=1 && context_.type<=3) {
        if (resources_) resources_->Release(texture_,context_);
        else texture_->Release();
    } else if (resources_ && local) {
        resources_->DrainTextures();
    }
    texture_ = nullptr;
    context_ = {};
}
IDirect3DCubeTexture9* TextureD3D9::CubeTexture() const { // 0xbaba10
    return context_.type==2 ? static_cast<IDirect3DCubeTexture9*>(texture_) : nullptr;
}
IDirect3DVolumeTexture9* TextureD3D9::VolumeTexture() const { // 0xbaba30
    return context_.type==3 ? static_cast<IDirect3DVolumeTexture9*>(texture_) : nullptr;
}

TextureD3D10::TextureD3D10(ID3D10Device* d,const TextureContext& c,ID3D10Texture2D* t,
                           ID3D10ShaderResourceView* view) // 0xbb81c0, 0xbb8530
    : TextureAccess10({},d,t), view_(view) {
    context_ = c;
    if (!t) { Reset(); return; }
    D3D10_TEXTURE2D_DESC desc{};
    t->GetDesc(&desc);
    context_.levels = desc.MipLevels;
    context_.width = desc.Width;
    context_.height = desc.Height;
    // 0xbb8582 branches to teardown for a positive level count.
    if (desc.MipLevels != 0) { Reset(); return; }
    context_.bytes = {};
    requestedFormat_ = context_.format;
    context_.format = TextureFormat10(desc.Format);
    if (context_.format != 20) Reset();
}
TextureD3D10::~TextureD3D10() { Reset(); } // 0xbb81a0, 0xbb8260
void TextureD3D10::Reset() { // 0xbb8620
    locks_.clear();
    if (texture_) texture_->Release();
    texture_ = nullptr;
    if (view_) view_->Release();
    view_ = nullptr;
    context_ = {};
}

} // namespace gpg::gal
