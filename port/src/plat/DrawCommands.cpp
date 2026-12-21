#include "gpg/DrawCommands.h"
#include <windows.h>
#include <d3d9.h>
#include <d3d10.h>

namespace gpg::gal {

// 0xb9d3f0 after copying the selected OutputContext. Device calls update
// the cache even on a failed HRESULT, matching the original.
void DrawCommands9::Bind(const Surfaces9& s) {
    if (s.first) {
        if (first_ != *s.first) {
            device_->SetRenderTarget(0,*s.first);
            first_ = *s.first;
        }
        // 0xb9d43a..0xb9d490: repeating the same non-null second surface
        // enters the unbind branch. SC2 alternates on consecutive repeats.
        if (s.second && second_ != *s.second) {
            device_->SetRenderTarget(1,*s.second);
            second_ = *s.second;
        } else if (second_) {
            device_->SetRenderTarget(1,nullptr);
            second_ = nullptr;
        }
    } else if (s.cubeFace) {
        if (first_ != *s.cubeFace) {
            device_->SetRenderTarget(0,*s.cubeFace);
            first_ = *s.cubeFace;
        }
        if (second_) {
            device_->SetRenderTarget(1,nullptr);
            second_ = nullptr;
        }
    } else if (first_) {
        device_->SetRenderTarget(0,nullptr);
        device_->SetRenderTarget(1,nullptr);
        first_ = second_ = nullptr;
    }
    auto d = s.depth.value_or(nullptr);
    if (depth_ != d) {
        device_->SetDepthStencilSurface(d);
        depth_ = d;
    }
}

// 0xb9d560
void DrawCommands9::Clear(bool color, bool depth, bool stencil, uint32_t argb, float z, uint32_t mask) {
    DWORD flags = (color ? D3DCLEAR_TARGET : 0) | (depth ? D3DCLEAR_ZBUFFER : 0) |
                  (stencil ? D3DCLEAR_STENCIL : 0);
    if (flags) device_->Clear(0,nullptr,flags,argb,z,mask);
}

bool DrawCommands9::SetLayout(IDirect3DVertexDeclaration9* layout) { // 0xb9d660
    return SUCCEEDED(device_->SetVertexDeclaration(layout));
}

// 0xb9d740. Offset and frequency use 32-bit arithmetic, including wrap.
void DrawCommands9::SetVertexBuffer(uint32_t stream, IDirect3DVertexBuffer9* buffer,
                                    const VertexBufferContext& c, uint32_t frequency, uint32_t startVertex) {
    device_->SetStreamSource(stream,buffer,c.stride * startVertex,c.stride);
    UINT rate = 1;
    if (c.type == 2) rate = D3DSTREAMSOURCE_INDEXEDDATA | frequency;
    else if (c.type == 3) rate = D3DSTREAMSOURCE_INSTANCEDATA | 1;
    device_->SetStreamSourceFreq(stream,rate);
}
void DrawCommands9::UnsetVertexBuffer(uint32_t stream) { // 0xb9d830
    device_->SetStreamSource(stream,nullptr,0,0);
}
void DrawCommands9::SetIndexBuffer(IDirect3DIndexBuffer9* buffer) { // 0xb9d850
    device_->SetIndices(buffer);
}
void DrawCommands9::UnsetIndexBuffer() { device_->SetIndices(nullptr); } // 0xb9d8e0

// Table 0x133c4cc. Both 0 and 6 use point lists in the D3D9 path.
static D3DPRIMITIVETYPE Topology9(uint32_t t) {
    return t >= 1 && t <= 5 ? D3DPRIMITIVETYPE(t) : D3DPT_POINTLIST;
}
void DrawCommands9::Draw(const DrawContext& c) { // 0xb9da30
    device_->DrawPrimitive(Topology9(c.topology),c.firstVertex,c.Primitives());
}
void DrawCommands9::DrawIndexed(const DrawIndexedContext& c) { // 0xb9da80
    device_->DrawIndexedPrimitive(Topology9(c.topology),c.baseVertex,c.minVertex,c.vertexCount,
                                  c.firstIndex,c.Primitives());
}

// 0xbb2010. SC2 submits only its first color view here.
void DrawCommands10::Bind(Views10 views) {
    device_->OMSetRenderTargets(1,&views.first,views.depth);
}

// 0xbb2060. SC2 passes the channel bytes as floats without dividing by 255.
void DrawCommands10::Clear(Views10 views, bool color, bool depth, bool stencil, uint32_t argb,
                           float z, uint32_t mask) {
    if (color && views.first) {
        float rgba[] = {float((argb >> 16) & 255),float((argb >> 8) & 255),float(argb & 255),float(argb >> 24)};
        device_->ClearRenderTargetView(views.first,rgba);
    }
    const UINT flags = (depth ? D3D10_CLEAR_DEPTH : 0) | (stencil ? D3D10_CLEAR_STENCIL : 0);
    if (flags && views.depth) device_->ClearDepthStencilView(views.depth,flags,z,UINT8(mask));
}

bool DrawCommands10::SetLayout(ID3D10InputLayout* layout) { // 0xbb2180
    device_->IASetInputLayout(layout);
    return true;
}

void DrawCommands10::SetVertexBuffer(uint32_t stream, ID3D10Buffer* buffer, // 0xbb2210
                                     const VertexBufferContext& c, uint32_t frequency, uint32_t startVertex) {
    if (stream >= 16) return;
    UINT stride = c.stride;
    UINT offset = stride * startVertex;
    device_->IASetVertexBuffers(stream,1,&buffer,&stride,&offset);
    frequencies_[stream] = frequency;
}
void DrawCommands10::SetIndexBuffer(ID3D10Buffer* buffer, const IndexBufferContext& c) { // 0xbb22e0
    device_->IASetIndexBuffer(buffer,c.format == 2 ? DXGI_FORMAT_R32_UINT : DXGI_FORMAT_R16_UINT,0);
}

// Table 0x133d0b0 includes adjacency topologies. Only stream 0 determines
// instancing. The indexed D3D10 path always passes zero for the base vertex.
static D3D10_PRIMITIVE_TOPOLOGY Topology10(uint32_t t) {
    if (t > 9) return D3D10_PRIMITIVE_TOPOLOGY_UNDEFINED;
    return D3D10_PRIMITIVE_TOPOLOGY(t <= 5 ? t : t + 4);
}
void DrawCommands10::Draw(const DrawContext& c) { // 0xbb2390
    device_->IASetPrimitiveTopology(Topology10(c.topology));
    if (frequencies_[0] < 2) device_->Draw(c.vertexCount,c.firstVertex);
    else device_->DrawInstanced(c.vertexCount,frequencies_[0],c.firstVertex,0);
}
void DrawCommands10::DrawIndexed(const DrawIndexedContext& c) { // 0xbb23f0
    device_->IASetPrimitiveTopology(Topology10(c.topology));
    if (frequencies_[0] < 2) device_->DrawIndexed(c.indexCount,c.firstIndex,0);
    else device_->DrawIndexedInstanced(c.indexCount,frequencies_[0],c.firstIndex,0,0);
}

} // namespace gpg::gal
