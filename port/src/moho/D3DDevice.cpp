#include "D3DDevice.h"
#include "gpg/PipelineState.h"

namespace Moho {
namespace gal = gpg::gal;

namespace {
// Inclusive ranges recovered from the nine dispatch tables at 0x430110
// through 0x43071d and the immediate comparisons around each dispatch.
struct Range { uint16_t first, last; };
constexpr Range nvidia0[]{
    {0x0040,0x0048}, {0x004e,0x004e}, {0x00c0,0x00c3}, {0x00cd,0x00ce}, {0x00f1,0x00f4},
    {0x00f6,0x00f6}, {0x00f8,0x00f9}, {0x0140,0x0143}, {0x0145,0x0145}, {0x0147,0x0147},
    {0x014a,0x014a}, {0x014c,0x014f}, {0x0160,0x0163}, {0x0165,0x0165}, {0x0169,0x016a},
    {0x0211,0x0212}, {0x0215,0x0215}, {0x0218,0x0218}, {0x0221,0x0222}, {0x0240,0x0242},
    {0x0245,0x0245}, {0x03d0,0x03d2}, {0x03d5,0x03d5}, {0x053a,0x053b}, {0x053e,0x053e},
    {0x07e0,0x07e3}, {0x07e5,0x07e5}
};
constexpr Range nvidia1[]{
    {0x0090,0x0093}, {0x0095,0x0095}, {0x009d,0x009d}, {0x00f5,0x00f5}, {0x01d0,0x01d1},
    {0x01d3,0x01d3}, {0x01db,0x01db}, {0x01dd,0x01df}, {0x0290,0x0295}, {0x029c,0x029f},
    {0x02e0,0x02e4}, {0x0390,0x0395}, {0x039e,0x039e}, {0x0404,0x0404}, {0x0406,0x0406},
    {0x0420,0x0420}, {0x0422,0x0424}, {0x042c,0x042c}, {0x0641,0x0641}, {0x06e0,0x06e4},
    {0x0848,0x084d}, {0x084f,0x084f}
};
constexpr Range ati1[]{
    {0x3151,0x3151}, {0x3171,0x3171}, {0x7100,0x7106}, {0x7108,0x710c}, {0x710e,0x710f},
    {0x7120,0x7120}, {0x7124,0x7125}, {0x7128,0x712c}, {0x712e,0x712f}, {0x7140,0x7140},
    {0x7142,0x7143}, {0x7145,0x7147}, {0x7149,0x714e}, {0x7152,0x7153}, {0x715e,0x7160},
    {0x7162,0x7163}, {0x7166,0x7167}, {0x716d,0x716e}, {0x7172,0x7173}, {0x717e,0x7181},
    {0x7183,0x7183}, {0x7186,0x7188}, {0x718a,0x718d}, {0x718f,0x718f}, {0x7193,0x7193},
    {0x7196,0x7196}, {0x719b,0x719b}, {0x719f,0x71a1}, {0x71a3,0x71a3}, {0x71a7,0x71a7},
    {0x71af,0x71af}, {0x71b3,0x71b3}, {0x71bb,0x71bb}, {0x71bf,0x71c7}, {0x71cd,0x71ce},
    {0x71d2,0x71d2}, {0x71d4,0x71d6}, {0x71da,0x71da}, {0x71de,0x71de}, {0x71e0,0x71e3},
    {0x71e6,0x71e7}, {0x71ed,0x71ee}, {0x71f2,0x71f2}, {0x71fa,0x71fa}, {0x7210,0x7211},
    {0x7240,0x7240}, {0x7243,0x724f}, {0x7260,0x7260}, {0x7263,0x726f}, {0x7280,0x7280},
    {0x7284,0x7284}, {0x7288,0x7288}, {0x7291,0x7291}, {0x7293,0x7293}, {0x72a0,0x72a0},
    {0x72a8,0x72a8}, {0x72b1,0x72b1}, {0x72b3,0x72b3}, {0x791e,0x791f}, {0x9405,0x9405},
    {0x940a,0x940b}, {0x940f,0x940f}, {0x9450,0x9450}, {0x9452,0x9452}, {0x9487,0x9487},
    {0x948f,0x948f}, {0x9491,0x9491}, {0x949e,0x949f}, {0x94a3,0x94a3}, {0x94b1,0x94b1},
    {0x94c1,0x94c1}, {0x94c3,0x94c5}, {0x94c7,0x94c9}, {0x94cb,0x94cc}, {0x9511,0x9511},
    {0x9519,0x9519}, {0x9540,0x9541}, {0x954e,0x954f}, {0x9552,0x9553}, {0x9555,0x9555},
    {0x9557,0x9557}, {0x9581,0x9581}, {0x9583,0x9583}, {0x9586,0x9589}, {0x958b,0x9591},
    {0x9593,0x9593}, {0x9595,0x9599}, {0x959b,0x959b}, {0x95c0,0x95c0}, {0x95c2,0x95c2},
    {0x95c4,0x95c7}, {0x95c9,0x95c9}, {0x95cc,0x95cf}, {0x9610,0x9616}, {0x9710,0x9713}
};
template<std::size_t N> bool Includes(const Range (&ranges)[N], uint32_t device) {
    for (auto r : ranges) {
        if (device < r.first) return false;
        if (device <= r.last) return true;
    }
    return false;
}
void SetOutput(gal::Renderer& renderer, ID3DRenderTarget& c, ID3DDepthStencil& d) {
    auto depth = d.GetDepth();
    renderer.SetOutput(gal::OutputContext(c.GetTarget(), std::move(depth), ~0u, ~0u));
}
} // namespace

gal::Renderer* CD3DDevice::GetRenderer() const {
    return dynamic_cast<gal::Renderer*>(gal::Device::GetInstance());
}

unsigned CD3DDevice::AdapterClass(unsigned head) const {
    const auto& h = GetRenderer()->GetContext().GetHead(head);
    switch (h.vendorId) {
    case 0x8086: return 0;
    case 0x10de:
        if (Includes(nvidia0, h.deviceId)) return 0;
        return Includes(nvidia1, h.deviceId) ? 1 : 2;
    case 0x1002: return Includes(ati1, h.deviceId) ? 1 : 2;
    default: return 1;
    }
}

uint32_t CD3DDevice::Width(unsigned head) const {
    auto* d = GetRenderer();
    return d ? d->GetContext().GetHead(head).mode.width : 0;
}
uint32_t CD3DDevice::Height(unsigned head) const {
    auto* d = GetRenderer();
    return d ? d->GetContext().GetHead(head).mode.height : 0;
}
CD3DDevice::Pair CD3DDevice::Size(unsigned head) const {
    auto height = Height(head);
    return {Width(head), height};
}
float CD3DDevice::AspectRatio(unsigned head) const {
    // The x87 numerator is explicitly rounded to float before division.
    const float width = float(Width(head));
    return float(double(width) / Height(head));
}
void CD3DDevice::ApplyCursor() {
    if (auto* d = GetRenderer()) d->ApplyCursor();
}
void CD3DDevice::ShowCursor(bool visible) {
    if (auto* d = GetRenderer()) {
        d->ShowCursor(visible);
        mCursorVisible = visible;
    }
}
bool CD3DDevice::SetCursor(Point hotspot, Texture texture) {
    if (!GetRenderer() || !texture || !texture->GetTexture()) return false;
    auto* d = GetRenderer();
    mCursor.hotspot = hotspot;
    mCursor.texture = texture->GetTexture();
    d->SetCursor(mCursor);
    return true;
}
void CD3DDevice::GetViewport(Pair& position, Pair& size, float& nearZ, float& farZ) const {
    gal::Viewport v{0,0,0,0,0,1};
    GetRenderer()->GetViewport(v);
    position = {v.x,v.y};
    size = {v.width,v.height};
    nearZ = v.minDepth;
    farZ = v.maxDepth;
}
void CD3DDevice::SetViewport(Pair position, Pair size, float nearZ, float farZ) {
    GetRenderer()->SetViewport({position.x,position.y,size.x,size.y,nearZ,farZ});
}

void CD3DDevice::BeginScene() {
    if (mInScene) return;
    GetRenderer()->BeginScene();
    mInScene = true;
}
void CD3DDevice::BeginScene(unsigned head, bool clear, uint32_t argb, float z, uint32_t mask) { // 0x431ae0
    auto depth = HeadDepth(head);
    auto color = HeadColor(head);
    if (color && depth) BeginScene(*color,*depth,clear,argb,z,mask);
}
void CD3DDevice::BeginScene(ID3DRenderTarget& c, ID3DDepthStencil& d, bool clear, uint32_t argb,
                            float z, uint32_t mask) {                             // 0x431be0
    if (mInScene) return;
    auto* renderer = GetRenderer();
    SetOutput(*renderer,c,d);
    renderer->BeginScene();
    renderer->Clear(clear,clear,clear,argb,z,mask);
    mInScene = true;
}
void CD3DDevice::Clear(unsigned head, bool clear, uint32_t argb, float z, uint32_t mask) { // 0x431cd0
    auto depth = HeadDepth(head);
    auto color = HeadColor(head);
    if (color && depth) Clear(*color,*depth,clear,argb,z,mask);
}
void CD3DDevice::Clear(ID3DRenderTarget& c, ID3DDepthStencil& d, bool clear, uint32_t argb,
                       float z, uint32_t mask) {                                  // 0x431dd0
    auto* renderer = GetRenderer();
    SetOutput(*renderer,c,d);
    renderer->Clear(clear,clear,clear,argb,z,mask);
}
void CD3DDevice::EndScene() {
    if (!mInScene) return;
    GetRenderer()->EndScene();
    mInScene = false;
}

void CD3DDevice::SetColorWrite(bool color, bool alpha) {                          // 0x432870
    if (auto* d = GetRenderer()) {
        if (auto pipeline = d->GetPipelineState()) pipeline->SetColorWrite(color,alpha);
    }
}
uint32_t CD3DDevice::GetThreadId() const {                                        // 0x432890
    auto* d = GetRenderer();
    return d ? d->GetThreadId() : ~0u;
}
bool CD3DDevice::OnDeviceThread() const {                                         // 0x4328b0
    return GetThreadId() == ::GetCurrentThreadId();
}
void CD3DDevice::BlankFrame() {
    if (auto* d = GetRenderer()) {
        d->BeginScene();
        d->Clear(true,true,true,0xff000000u,1,0);
        d->EndScene();
    }
}

} // namespace Moho
