#include "gpg/PipelineState.h"
#include <d3d10.h>
#include <cfloat>

namespace gpg::gal {

PipelineStateD3D10::PipelineStateD3D10(ID3D10Device* device) : device_(device) { // 0xbb7700
    device_->AddRef();
    CreateStates(initial_,false);
    CreateStates(technique_,true);
}
PipelineStateD3D10::~PipelineStateD3D10() { // 0xbb77a0
    device_->Release();
    auto release=[](States& s) {
        if (s.raster) s.raster->Release();
        if (s.depth) s.depth->Release();
        if (s.blend) s.blend->Release();
    };
    release(initial_);
    if (sampler_) sampler_->Release();
    release(technique_);
}

// 0xbb79c0, 0xbb7bb0. Only the initial set creates a sampler.
void PipelineStateD3D10::CreateStates(States& s, bool technique) {
    D3D10_RASTERIZER_DESC raster{};
    raster.FillMode = D3D10_FILL_SOLID;
    raster.CullMode = technique ? D3D10_CULL_BACK : D3D10_CULL_NONE;
    raster.FrontCounterClockwise = !technique;
    raster.MultisampleEnable = TRUE;
    device_->CreateRasterizerState(&raster,&s.raster);

    D3D10_DEPTH_STENCIL_DESC depth{};
    depth.DepthEnable = TRUE;
    depth.DepthWriteMask = D3D10_DEPTH_WRITE_MASK_ALL;
    depth.DepthFunc = technique ? D3D10_COMPARISON_LESS_EQUAL : D3D10_COMPARISON_ALWAYS;
    depth.FrontFace = depth.BackFace = {D3D10_STENCIL_OP_KEEP,D3D10_STENCIL_OP_KEEP,
                                        D3D10_STENCIL_OP_KEEP,D3D10_COMPARISON_ALWAYS};
    device_->CreateDepthStencilState(&depth,&s.depth);

    D3D10_BLEND_DESC blend{};
    blend.SrcBlend = blend.SrcBlendAlpha = D3D10_BLEND_ONE;
    blend.DestBlend = blend.DestBlendAlpha = D3D10_BLEND_ZERO;
    blend.BlendOp = blend.BlendOpAlpha = D3D10_BLEND_OP_ADD;
    blend.RenderTargetWriteMask[0] = D3D10_COLOR_WRITE_ENABLE_ALL;
    device_->CreateBlendState(&blend,&s.blend);

    if (!technique) {
        D3D10_SAMPLER_DESC sample{};
        sample.Filter = D3D10_FILTER_MIN_MAG_LINEAR_MIP_POINT;
        sample.AddressU = sample.AddressV = sample.AddressW = D3D10_TEXTURE_ADDRESS_WRAP;
        sample.MaxAnisotropy = 1;
        sample.ComparisonFunc = D3D10_COMPARISON_ALWAYS;
        sample.MaxLOD = FLT_MAX;
        device_->CreateSamplerState(&sample,&sampler_);
    }
}

void PipelineStateD3D10::Bind(const States& s) {
    device_->RSSetState(s.raster);
    device_->OMSetDepthStencilState(s.depth,0);
    device_->OMSetBlendState(s.blend,nullptr,~0u);
}
void PipelineStateD3D10::Defaults() { // 0xbb7880
    Bind(initial_);
    for (UINT i=0; i<16; ++i) device_->PSSetSamplers(i,1,&sampler_);
}
void PipelineStateD3D10::BeforeTechnique() { Bind(technique_); } // 0xbb2470
void PipelineStateD3D10::ClearTextures() { // 0xbb2130, 0xbb7910
    for (UINT i=0; i<128; ++i) ClearTexture(i);
}
void PipelineStateD3D10::ClearTexture(DWORD i) { // 0xbb2140
    ID3D10ShaderResourceView* empty=nullptr;
    device_->PSSetShaderResources(i,1,&empty);
}

} // namespace gpg::gal
