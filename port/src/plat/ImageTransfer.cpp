#include "gpg/ImageTransfer.h"

namespace gpg::gal {

void ImageTransfer9::Texture(IDirect3DTexture9* src,IDirect3DTexture9* dst,
                             const RECT* from,const RECT* to) const { // 0xb9c990
    if (!src || !dst) return;
    IDirect3DSurface9 *a = nullptr, *b = nullptr;
    src->GetSurfaceLevel(0,&a);
    dst->GetSurfaceLevel(0,&b);
    if (a && b) load(b,nullptr,to,a,nullptr,from,D3DX_DEFAULT,0);
    if (a) a->Release();
    if (b) b->Release();
    filter(dst,nullptr,0,D3DX_DEFAULT);
}
void ImageTransfer9::Stretch(IDirect3DSurface9* src,IDirect3DSurface9* dst,
                             const RECT* from,const RECT* to,bool linear) const { // 0xb9ca90
    device->StretchRect(src,from,dst,to,linear ? D3DTEXF_LINEAR : D3DTEXF_POINT);
}
void ImageTransfer9::Readback(IDirect3DSurface9* src,IDirect3DTexture9* dst) const { // 0xb9cae0
    if (!dst) return;
    IDirect3DSurface9* surface = nullptr;
    dst->GetSurfaceLevel(0,&surface);
    if (surface) {
        device->GetRenderTargetData(src,surface);
        surface->Release();
    }
}
void ImageTransfer9::Update(IDirect3DTexture9* src,IDirect3DTexture9* dst) const { // 0xb9cb60
    device->UpdateTexture(src,dst);
}

namespace {
template<class C>
bool Compatible(const C& a,const C& b) {
    return a.width==b.width && a.height==b.height && a.format==b.format;
}
void Region(ID3D10Device* d,ID3D10Texture2D* src,ID3D10Texture2D* dst,const RECT* from,const RECT* to) {
    D3D10_BOX box{};
    if (from) box = {UINT(from->left),UINT(from->top),0,UINT(from->right),UINT(from->bottom),1};
    d->CopySubresourceRegion(dst,0,to ? to->left : 0,to ? to->top : 0,0,src,0,from ? &box : nullptr);
}
}

void ImageTransfer10::Texture(TextureView10 src,TextureView10 dst,
                              const RECT* from,const RECT* to) const { // 0xbb1560
    if (Compatible(src.context,dst.context)) {
        Region(device,src.texture,dst.texture,from,to);
        return;
    }
    // Convert through an in-memory DDS at the destination resolution.
    ID3D10Blob* blob = nullptr;
    encode.create(0,&blob);
    auto* empty = blob;
    encode.memory(src.texture,4,&blob);
    if (empty && empty!=blob) empty->Release();
    if (!blob) return;
    ImageOptions10 options;
    options.width = dst.context.width;
    options.height = dst.context.height;
    options.levels = dst.context.levels;
    options.format = NativeFormat10(dst.context.format);
    ID3D10Resource* resource = nullptr;
    const size_t bytes = blob->GetBufferSize();
    const void* data = blob->GetBufferPointer();
    decode(device,data,bytes,&options,nullptr,&resource);
    if (resource) {
        ID3D10Texture2D* converted = nullptr;
        resource->QueryInterface(Texture2DIID,reinterpret_cast<void**>(&converted));
        resource->Release();
        if (converted) {
            device->CopyResource(dst.texture,converted);
            converted->Release();
        }
    }
    blob->Release();
}
void ImageTransfer10::Stretch(TargetView10 src,TargetView10 dst,
                              const RECT* from,const RECT* to,bool) const { // 0xbb1810
    if (Compatible(src.context,dst.context))
        Region(device,src.texture,dst.texture,from,to);
    else
        DrawBlit(dst.target,dst.context.width,dst.context.height,src.shader);
}
void ImageTransfer10::Readback(ID3D10Texture2D* src,ID3D10Texture2D* dst) const { // 0xbb19b0
    device->CopyResource(dst,src);
}
void ImageTransfer10::DrawBlit(ID3D10RenderTargetView* dst,UINT w,UINT h,
                               ID3D10ShaderResourceView* src) const { // 0xbb3820
    UINT count = 1;
    D3D10_VIEWPORT old{};
    device->RSGetViewports(&count,&old);
    if (dst) {
        D3D10_VIEWPORT viewport{0,0,w,h,0.0f,1.0f};
        device->RSSetViewports(1,&viewport);
    }
    ID3D10RenderTargetView* previous = nullptr;
    ID3D10DepthStencilView* depth = nullptr;
    device->OMGetRenderTargets(1,&previous,&depth);
    device->IASetInputLayout(blit.layout);
    UINT stride = 20, offset = 0;
    device->IASetVertexBuffers(0,1,&blit.vertices,&stride,&offset);
    device->IASetPrimitiveTopology(D3D10_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    if (dst) device->OMSetRenderTargets(1,&dst,nullptr);
    D3D10_TECHNIQUE_DESC technique{};
    blit.technique->GetDesc(&technique);
    for (UINT i=0; i<technique.Passes; ++i) {
        blit.effect->GetVariableByName("g_txSource")->AsShaderResource()->SetResource(src);
        blit.technique->GetPassByIndex(i)->Apply(0);
        device->Draw(4,0);
    }
    device->RSSetViewports(1,&old);
    device->OMSetRenderTargets(1,&previous,depth);
    // OMGetRenderTargets gives the caller a reference to each returned view.
    if (previous) previous->Release();
    if (depth) depth->Release();
}

} // namespace gpg::gal
