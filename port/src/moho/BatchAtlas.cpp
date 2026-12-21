#include "BatchAtlas.h"
#include "D3DDevice.h"
#include "TextureVertex.h"
#include <algorithm>
#include <cstring>

namespace Moho {
namespace {

class DeviceExitListener final : public D3DDeviceListener {
    static std::unique_ptr<DeviceExitListener> active;                           // 0x18ccca4
    gpg::DListNode textures;
public:
    explicit DeviceExitListener(CD3DDevice& device) { device.Subscribe(*this); } // 0x44cd30
    ~DeviceExitListener() override { textures.Unlink(); }                         // 0x453f60
    void OnDeviceEvent(const SD3DDeviceEvent& event) override {                   // 0x44cdb0
        if (event.type != SD3DDeviceEvent::Lost || !event.initialOrFinal) return;
        for (auto* node = textures.mNext; node != &textures; node = node->mNext)
            static_cast<CD3DBatchTexture*>(node)->sheet.reset();
        active.reset();
    }
    static void Track(CD3DDevice& device, CD3DBatchTexture& texture) {           // 0x44ce10
        if (!active) active = std::make_unique<DeviceExitListener>(device);
        texture.MoveToTailOf(&active->textures);
    }
};
std::unique_ptr<DeviceExitListener> DeviceExitListener::active;

uint32_t TextureExtent(uint32_t dimension) {
    uint32_t n = 1;
    while (n < dimension && n < 0x80000000u) n <<= 1;
    return n;
}

} // namespace

std::shared_ptr<ID3DTextureSheet> CD3DBatchTexture::GetSheet(TextureUV& scale, TextureUV& bias,
                                                            CD3DDevice& device) {
    const auto w = TextureExtent(width + 2 * border);
    const auto h = TextureExtent(height + 2 * border);
    if (!sheet && device.GetResources()) {
        sheet = device.GetResources()->CreateTexture(w, h, 12);
        if (sheet) {
            uint32_t pitch;
            void* data;
            if (sheet->Lock(pitch, data)) {
                CopyTo(data, pitch);
                sheet->Unlock();
            }
            DeviceExitListener::Track(device, *this);
        }
    }
    bias = {float(border) / w, float(border) / h};
    scale = {float(width) / w, float(height) / h};
    return sheet;
}

BatchAtlas::BatchAtlas(CD3DDevice& device) : BatchAtlas(*device.GetResources()) {}

BatchAtlas::BatchAtlas(ID3DDeviceResources& resources) : pixels(width * height) {
    for (auto& sheet : sheets) sheet = resources.CreateTexture(width, height, 12);
    Clear();
}

const BatchAtlas::Bounds* BatchAtlas::Place(const Key& texture) {
    if (!texture) return nullptr;
    auto it = positions.find(texture);
    if (it != positions.end()) return &it->second;
    const uint32_t pad = texture->border;
    if (uint64_t(texture->width) + 2ull * pad > width ||
        uint64_t(texture->height) + 2ull * pad > height) return nullptr;
    const uint32_t w = (texture->width + 2 * pad + 3) & ~3u;
    const uint32_t h = (texture->height + 2 * pad + 3) & ~3u;
    Rect r;
    if (!Find(r, int(w), int(h))) return nullptr;
    Reserve(r);
    const Bounds bounds{float(r.left + pad) / width, float(r.top + pad) / height,
                        float(r.right - pad) / width, float(r.bottom - pad) / height};
    const auto& placed = positions.emplace(texture, bounds).first->second;
    // Each DXT5 block occupies four columns by four rows and stores 16 bytes.
    texture->CopyTo(pixels.data() + width * r.top + 4 * r.left, 4 * width);
    dirty = true;
    return &placed;
}

void BatchAtlas::Clear() {
    positions.clear();
    free.clear();
    AddFree({0, 0, int(width), int(height)});
    std::fill(pixels.begin(), pixels.end(), 0);
    dirty = true;
    Upload();
}

void BatchAtlas::Upload() {
    current = (current - 1) & 1;
    auto& sheet = sheets[current];
    uint32_t pitch;
    void* data;
    if (sheet && sheet->Lock(pitch, data)) {
        if (pitch == width * 4) {
            std::memcpy(data, pixels.data(), width * height);
        } else {
            auto* dest = static_cast<unsigned char*>(data);
            for (uint32_t i = 0; i < height / 4; ++i)
                std::memcpy(dest + std::size_t(i) * pitch, pixels.data() + i * width * 4, width * 4);
        }
        sheet->Unlock();
    }
    dirty = false;
}

std::shared_ptr<ID3DTextureSheet> BatchAtlas::GetSheet() {
    if (dirty) Upload();
    return sheets[current];
}

bool BatchAtlas::Find(Rect& out, int w, int h) const {
    bool found = false;
    for (const auto& r : free) {
        if (w > r.right - r.left || h > r.bottom - r.top) continue;
        if (!found || r.top < out.top || (r.top == out.top && r.left < out.left)) {
            out = {r.left, r.top, r.left + w, r.top + h};
            found = true;
        }
    }
    return found;
}

bool BatchAtlas::Rect::Empty() const { return left >= right || top >= bottom; } // 0x4550b0

bool BatchAtlas::Rect::Intersects(const Rect& r) const {                       // 0x4550d0
    return left < r.right && r.left < right && top < r.bottom && r.top < bottom &&
           !Empty() && !r.Empty();
}

void BatchAtlas::Reserve(const Rect& used) {
    std::vector<Rect> old;
    old.swap(free);
    for (const auto& r : old) {
        if (!used.Intersects(r)) {
            AddFree(r);
            continue;
        }
        if (r.left < used.left) AddFree({r.left, r.top, used.left, r.bottom});
        if (r.top < used.top) AddFree({r.left, r.top, r.right, used.top});
        if (r.right > used.right) AddFree({used.right, r.top, r.right, r.bottom});
        if (r.bottom > used.bottom) AddFree({r.left, used.bottom, r.right, r.bottom});
    }
}

void BatchAtlas::AddFree(const Rect& rect) {
    auto contains = [](const Rect& a, const Rect& b) {
        return a.left <= b.left && a.top <= b.top && a.right >= b.right && a.bottom >= b.bottom;
    };
    auto out = free.begin();
    for (const auto& r : free) {
        if (contains(r, rect)) return;
        if (!contains(rect, r)) *out++ = r;
    }
    free.erase(out, free.end());
    free.push_back(rect);
}

} // namespace Moho
