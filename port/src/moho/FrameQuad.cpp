#include "FrameQuad.h"
#include <cstring>

namespace Moho::draw {
void FrameQuad::Initialize(ID3DDeviceResources& resources,ShaderBindings& shaders) {
    Reset();
    auto* format=resources.GetVertexFormat(3);
    if (!format) return;
    sheet.reset(resources.CreateVertexSheet(0,4,format));
    if (!sheet) return;
    static constexpr float vertices[4][8]{
        {-1,-1,1,1,0,1,0,0},
        { 1,-1,1,1,1,1,1,0},
        {-1, 1,1,1,0,0,0,1},
        { 1, 1,1,1,1,0,1,1},
    };
    auto* stream=sheet->GetStream(0);
    if (!stream) return;
    void* data=stream->Lock(0,sheet->GetCount());
    if (!data) return;
    std::memcpy(data,vertices,sizeof vertices);
    sheet->GetStream(0)->Unlock();
    program=shaders.GetProgram("/effects/frame.hlsl","Frame",{},"DefaultState",3,true,true);
}
} // namespace Moho::draw