#include "D3DDevice.h"

namespace Moho {

bool CD3DDevice::Draw(const VertexRange& v, uint32_t topology) {                  // 0x432430
    auto* renderer = GetRenderer();
    auto* vertices = v.sheet;
    vertices->Bind();
    GetRenderer()->UnsetVertexBuffer(1);
    GetRenderer()->UnsetVertexBuffer(2);
    renderer->Draw({topology,v.Count(),uint32_t(v.base)});
    vertices->Unbind();
    return true;
}
void CD3DDevice::Bind(ID3DVertexSheet& v, ID3DIndexSheet& i) {                   // 0x4324f0
    mIndices = &i;
    mVertices = &v;
    v.Bind();
    mIndices->Bind();
}
void CD3DDevice::Unbind() {                                                      // 0x432520
    mVertices->Unbind();
    mVertices = nullptr;
    mIndices->Unbind();
    mIndices = nullptr;
}
bool CD3DDevice::DrawIndexed(uint32_t vertices, int32_t base, uint32_t indices, uint32_t first,
                             uint32_t topology) {                                 // 0x432550
    GetRenderer()->DrawIndexed({topology,vertices,indices,first,base});
    return true;
}
bool CD3DDevice::DrawIndexed(const VertexRange& v, const IndexRange& i, uint32_t topology) {
    // 0x4325d0. The empty range does nothing. Both automatic indexed
    // paths release only the vertex binding after submission.
    if (!v.Count()) return true;
    auto* renderer = GetRenderer();
    auto* vertices = v.sheet;
    vertices->Bind();
    i.sheet->Bind();
    renderer->DrawIndexed({topology,v.first,v.Count(),i.count,i.first,v.base});
    vertices->Unbind();
    return true;
}
bool CD3DDevice::DrawIndexed(ID3DVertexSheet& v, ID3DIndexSheet& i, uint32_t topology) { // 0x4326a0
    auto* renderer = GetRenderer();
    v.Bind();
    i.Bind();
    const auto indices = i.GetCount();
    const auto vertices = v.GetCount();
    renderer->DrawIndexed({topology,vertices,indices,0,0});
    v.Unbind();
    return true;
}
bool CD3DDevice::DrawSlotE8(uint32_t topology, uint32_t vertices, uint32_t indices,
                            uintptr_t a, uintptr_t b, uintptr_t c) {             // 0x432750
    GetRenderer()->SlotE8({topology,vertices,indices,0,0},a,b,c);
    return true;
}
bool CD3DDevice::DrawSlotE8(uint32_t topology, uint32_t, uint32_t vertices, uint32_t first,
                            uint32_t indices, uintptr_t a, uintptr_t b, uintptr_t c) { // 0x4327e0
    GetRenderer()->SlotE8({topology,vertices,indices,first,0},a,b,c);
    return true;
}

// Both resources are borrowed from the caller. Keep the temporary GAL
// references alive through the command, in the image's evaluation order.
void CD3DDevice::CopyTexture(const Texture& src, const Texture& dst, const RECT* from, const RECT* to) {
    CopyTexture(*src,*dst,from,to);                                               // 0x4329c0
}
void CD3DDevice::CopyTexture(ID3DTextureSheet& src, ID3DTextureSheet& dst, const RECT* from, const RECT* to) {
    auto* d = GetRenderer();                                                      // 0x4328d0
    auto target = dst.GetTexture();
    d->CopyTexture(src.GetTexture(),target,from,to);
}
void CD3DDevice::UpdateTexture(const Texture& src, const Texture& dst) {           // 0x4329e0
    auto* d = GetRenderer();
    auto* source = src.get();
    auto target = dst->GetTexture();
    d->UpdateTexture(source->GetTexture(),target);
}
void CD3DDevice::Stretch(const Color& src, const Color& dst, const RECT* from, const RECT* to, bool linear) {
    Stretch(*src,*dst,from,to,linear);                                            // 0x432bc0
}
void CD3DDevice::Stretch(ID3DRenderTarget& src, ID3DRenderTarget& dst, const RECT* from,
                         const RECT* to, bool linear) {                           // 0x432ad0
    auto* d = GetRenderer();
    auto target = dst.GetTarget();
    d->Stretch(src.GetTarget(),target,from,to,linear);
}
void CD3DDevice::Readback(const Color& src, const Texture& dst) {
    Readback(*src,*dst);                                                         // 0x432cc0
}
void CD3DDevice::Readback(ID3DRenderTarget& src, ID3DTextureSheet& dst) {         // 0x432be0
    auto* d = GetRenderer();
    auto target = dst.GetTexture();
    d->Readback(src.GetTarget(),target);
}

} // namespace Moho
