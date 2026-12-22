#pragma once
#include "D3DResources.h"
#include "ShaderBindings.h"

namespace Moho::draw {
struct FrameQuad {
    struct Release {
        void operator()(ID3DVertexSheet* sheet) const { sheet->Release(); }
    };
    std::unique_ptr<ID3DVertexSheet,Release> sheet;
    int program=0;
    void Reset() { sheet.reset(); }                                           // 0x9fd9c0, 0x9fdd00
    void Initialize(ID3DDeviceResources&,ShaderBindings&);                       // 0x9fd9e0
    template<class Host>
    void Draw(Host& device) const {                                            // 0x9fddf0
        device.Draw(VertexRange{sheet.get(),0,0,3},5);
    }
    template<class Host,class Library>
    void Draw(Host& device,Library& shaders,const std::string& state) const {     // 0x9fdd20
        if (program!=-1) shaders.SetProgram(program);
        const auto& states=shaders.Presets().renderStates;
        auto found=states.find(state);
        if (found!=states.end()) shaders.ApplyRenderStates(found->second);
        Draw(device);
    }
};
} // namespace Moho::draw
