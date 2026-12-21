#include "gpg/DisplayOutputs.h"
#include "gpg/TextureFactory.h"

namespace gpg::gal {

void DisplayOutputs::Initialize(IDirect3DDevice9* d, unsigned headCount, DrawCommands9& commands) {
    heads_ = std::make_unique<OutputContext[]>(headCount); // 0xb9ee00
    for (unsigned i=0; i<headCount; ++i) {
        IDirect3DSurface9* s = nullptr;
        d->GetBackBuffer(i,0,D3DBACKBUFFER_TYPE_MONO,&s);
        commands.Clear(true,false,false,0,0.0f,0);
        d->Present(nullptr,nullptr,nullptr,nullptr);
        if (!s) continue;
        D3DSURFACE_DESC desc{};
        s->GetDesc(&desc);
        IDirect3DSurface9* z = nullptr;
        d->CreateDepthStencilSurface(desc.Width,desc.Height,D3DFMT_D24S8,
                                     desc.MultiSampleType,desc.MultiSampleQuality,FALSE,&z,nullptr);
        heads_[i].colors[0] = std::make_shared<RenderTargetD3D9>(d,s);
        DepthStencilTargetContext depth(desc.Width,desc.Height);
        heads_[i].depth = std::make_shared<DepthStencilTargetD3D9>(d,depth,z);
    }
    commands = DrawCommands9(d); // Invalidate the three cached surface bindings.
}

void DisplayOutputs::Initialize(ID3D10Device* d, const std::vector<IDXGISwapChain*>& chains,
                                OutputContext& current) {
    heads_ = std::make_unique<OutputContext[]>(chains.size()); // 0xbb3200
    for (size_t i=0; i<chains.size(); ++i) {
        if (!chains[i]) continue;
        ID3D10Texture2D* t = nullptr;
        chains[i]->GetBuffer(0,Texture2DIID,reinterpret_cast<void**>(&t));
        if (!t) continue;
        D3D10_TEXTURE2D_DESC desc{};
        t->GetDesc(&desc);
        ID3D10RenderTargetView* r = nullptr;
        d->CreateRenderTargetView(t,nullptr,&r);
        D3D10_SHADER_RESOURCE_VIEW_DESC view{};
        view.Format = desc.Format;
        view.ViewDimension = desc.SampleDesc.Count > 1 ? D3D10_SRV_DIMENSION_TEXTURE2DMS
                                                       : D3D10_SRV_DIMENSION_TEXTURE2D;
        view.Texture2D.MipLevels = desc.MipLevels;
        ID3D10ShaderResourceView* v = nullptr;
        d->CreateShaderResourceView(t,&view,&v);
        heads_[i].colors[0] = std::make_shared<RenderTargetD3D10>(t,r,v);
        heads_[i].depth = CreateDepthStencilTarget10(d,DepthStencilTargetContext(desc.Width,desc.Height));
    }
    if (!chains.empty()) {
        current = heads_[0];
        DrawCommands10(d).Bind(ResolveViews10(current));
    }
}

} // namespace gpg::gal
