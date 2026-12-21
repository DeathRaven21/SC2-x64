#include "gpg/Texture.h"
#include <windows.h>
#include <d3d9.h>
#include <d3d10.h>

namespace gpg::gal {

TextureAccess9::TextureAccess9(const TextureContext& c, IDirect3DDevice9* d, IDirect3DTexture9* t)
    : Texture(c), device_(d), texture_(t) {}
IDirect3DTexture9* TextureAccess9::SurfaceTexture() const { // 0xbab9f0
    return context_.type==1 ? static_cast<IDirect3DTexture9*>(texture_) : nullptr;
}

TextureLock TextureAccess9::Lock(uint32_t level, const Rect2i& r, uint32_t flags) { // 0xbab480
    auto* t = SurfaceTexture();
    if (!t) return {};
    RECT area{r.x0,r.y0,r.x1,r.y1};
    DWORD access = 0;
    if (flags & TextureLock::Discard) access |= D3DLOCK_DISCARD;
    if (flags & TextureLock::Read) access |= D3DLOCK_READONLY;
    D3DLOCKED_RECT mapped{};
    HRESULT result = t->LockRect(level,&mapped,r.x0 == r.x1 ? nullptr : &area,access);
    // Both branches in the original record this level, including a failed lock.
    locked_ = true;
    level_ = level;
    if (FAILED(result)) return {};
    return {flags,level,uint32_t(mapped.Pitch),mapped.pBits};
}
bool TextureAccess9::Unlock(uint32_t level) { // 0xbab570
    auto* t = SurfaceTexture();
    if (!t || FAILED(t->UnlockRect(level))) return false;
    locked_ = false;
    level_ = 0;
    return true;
}
void TextureAccess9::Bind(uint32_t stage) { // 0xbab720
    device_->SetTexture(stage,texture_);
}

ID3D10Texture2D* CopyForRead(ID3D10Device* d, ID3D10Texture2D* source) { // 0xbb2510
    D3D10_TEXTURE2D_DESC desc{};
    source->GetDesc(&desc);
    desc.Usage = D3D10_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D10_CPU_ACCESS_READ;
    ID3D10Texture2D* copy = nullptr;
    d->CreateTexture2D(&desc,nullptr,&copy);
    if (copy) d->CopyResource(copy,source);
    return copy;
}
TextureAccess10::~TextureAccess10() {
    if (staging_) staging_->Release();
}
TextureLock TextureAccess10::Lock(uint32_t level, const Rect2i&, uint32_t flags) { // 0xbb82d0
    if (level >= locks_.size() || !texture_) return {};
    auto* t = texture_;
    D3D10_MAP access = D3D10_MAP_WRITE_DISCARD;
    if (!(flags & TextureLock::Discard) && (flags & TextureLock::Read)) {
        access = D3D10_MAP_READ;
        D3D10_TEXTURE2D_DESC desc{};
        t->GetDesc(&desc);
        if (!(desc.CPUAccessFlags & D3D10_CPU_ACCESS_READ)) {
            if (staging_) return {}; // only one staging slot on the device texture
            staging_ = CopyForRead(device_,t);
            if (!staging_) return {};
            t = staging_;
        }
    }
    D3D10_MAPPED_TEXTURE2D mapped{};
    t->Map(level,access,0,&mapped);
    return locks_[level] = {flags,level,mapped.RowPitch,mapped.pData};
}
bool TextureAccess10::Unlock(uint32_t level) { // 0xbb83b0
    auto* t = staging_ ? staging_ : texture_;
    if (!t) return false;
    t->Unmap(level);
    if (staging_) staging_->Release();
    staging_ = nullptr;
    return true;
}

} // namespace gpg::gal
