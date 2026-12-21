#include "gpg/ImageExport.h"
#include "gpg/Str.h"
#include <cstring>

namespace gpg::gal {
namespace {
template<class Buffer>
void CopyResult(Buffer* blob,MemBuffer<char>& out) {
    if (!blob) return;
    if (out.Size()!=blob->GetBufferSize()) {
        size_t size = blob->GetBufferSize();
        if (size>UINT32_MAX) return;
        out = AllocMemBuffer(unsigned(size));
    }
    size_t bytes = blob->GetBufferSize();
    const auto* data = blob->GetBufferPointer();
    if (bytes && bytes<=out.Size() && data) std::memcpy(out.mBegin,data,bytes);
}

constexpr uint32_t formats10[]{0,1,3,3,4}; // 0x133c464
bool Valid(ImageFormat f) { return uint32_t(f)<5; }

template<class T>
struct Owned {
    T* p = nullptr;
    Owned() = default;
    Owned(const Owned&) = delete;
    // A zero-byte allocation may succeed and then be replaced by the encoder.
    template<class F> HRESULT Encode(F encode) {
        auto* initial = p;
        auto hr = encode(&p);
        if (initial && initial!=p) initial->Release();
        return hr;
    }
    ~Owned() { if (p) p->Release(); }
};
}

void ImageExport9::Surface(IDirect3DSurface9* surface,const std::string& path,ImageFormat f) const {
    if (Valid(f)) write(path.c_str(),D3DXIMAGE_FILEFORMAT(f),surface,nullptr,nullptr); // 0xb9cd80
}
void ImageExport9::Cube(IDirect3DCubeTexture9* cube,const std::string& path) const {
    save(path.c_str(),D3DXIFF_DDS,cube,nullptr); // 0xb9cdd0
}
void ImageExport9::Texture(IDirect3DTexture9* t,const std::string& path,ImageFormat f,
                           MemBuffer<char>* out) const { // 0xb9cbd0
    if (!t || !Valid(f)) return;
    Owned<IDirect3DSurface9> surface;
    t->GetSurfaceLevel(0,&surface.p);
    if (!surface.p) return;
    if (out) {
        Owned<ID3DXBuffer> blob;
        create(0,&blob.p);
        blob.Encode([&](auto** p) { return memory(p,D3DXIMAGE_FILEFORMAT(f),surface.p,nullptr,nullptr); });
        CopyResult(blob.p,*out);
    } else {
        const auto wide = STR_Utf8ToWide(path.c_str());
        writeWide(wide.c_str(),D3DXIMAGE_FILEFORMAT(f),surface.p,nullptr,nullptr);
    }
}
void ImageExport9::ToDDS(IDirect3DTexture9* t,MemBuffer<char>& out) const { // 0xbab5d0
    if (!t) return;
    // This entry releases the surface before the buffer.
    Owned<ID3DXBuffer> blob;
    Owned<IDirect3DSurface9> surface;
    t->GetSurfaceLevel(0,&surface.p);
    if (!surface.p) return;
    create(0,&blob.p);
    blob.Encode([&](auto** p) { return memory(p,D3DXIFF_DDS,surface.p,nullptr,nullptr); });
    CopyResult(blob.p,out);
}

void ImageExport10::Surface(ID3D10Texture2D* surface,const std::string& path,ImageFormat f) const {
    if (Valid(f)) write(surface,formats10[uint32_t(f)],path.c_str()); // 0xbb1b30
}
void ImageExport10::Texture(ID3D10Texture2D* t,const std::string& path,ImageFormat f,
                            MemBuffer<char>* out) const { // 0xbb19f0
    if (!Valid(f)) return;
    if (!out) { Surface(t,path,f); return; }
    Owned<ID3D10Blob> blob;
    create(0,&blob.p);
    auto hr = blob.Encode([&](auto** p) { return memory(t,formats10[uint32_t(f)],p); });
    if (SUCCEEDED(hr)) CopyResult(blob.p,*out);
}
void ImageExport10::ToDDS(ID3D10Texture2D* t,MemBuffer<char>& out) const { // 0xbb8400
    Owned<ID3D10Blob> blob;
    create(0,&blob.p);
    blob.Encode([&](auto** p) { return memory(t,4,p); });
    CopyResult(blob.p,out);
}

} // namespace gpg::gal
