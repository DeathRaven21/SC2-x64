#pragma once
#include "BatchTexture.h"
#include "D3DResources.h"
#include <map>

namespace Moho {

class BatchAtlas {
public:
    struct Rect {
        int left, top, right, bottom;
        bool Empty() const;
        bool Intersects(const Rect&) const;
    };
    struct Bounds { float left, top, right, bottom; };
    explicit BatchAtlas(CD3DDevice& device);                                      // 0x44e410
    explicit BatchAtlas(ID3DDeviceResources& resources);
    BatchAtlas(const BatchAtlas&) = delete;
    BatchAtlas& operator=(const BatchAtlas&) = delete;
    uint32_t Width() const { return width; }
    uint32_t Height() const { return height; }
    const Bounds* Place(const std::shared_ptr<CD3DBatchTexture>& texture);          // 0x44e6d0
    void SetUI(bool value) { ui=value; }                                        // +0x39
    bool IsUI() const { return ui; }
    void Clear();                                                                // 0x44e8c0
    std::shared_ptr<ID3DTextureSheet> GetSheet();                                 // 0x44ea10

private:
    void Upload();                                                               // 0x44e960
    bool Find(Rect&, int w, int h) const;                                         // 0x44ea70
    void Reserve(const Rect&);                                                    // 0x44eaf0
    void AddFree(const Rect&);                                                    // 0x44ec80

    uint32_t width = 1024, height = 1024;
    std::vector<Rect> free;
    std::shared_ptr<ID3DTextureSheet> sheets[2];
    uint32_t current = 0;
    using Key = std::shared_ptr<CD3DBatchTexture>;
    std::map<Key, Bounds, std::owner_less<Key>> positions;
    bool dirty = false, ui = false;
    std::vector<unsigned char> pixels;
};

} // namespace Moho
