#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace gpg::gal {

struct DisplayMode {
    uint32_t width, height, refresh;
};
struct SampleMode {
    uint32_t type, quality;
    std::string description;
};

// A display head was 0x98 bytes on x86. Keep both window handles pointer-sized.
struct Head {
    void* focusWindow = nullptr;
    void* deviceWindow = nullptr;
    uint32_t deviceId = 0, vendorId = 0;
    bool fullscreen = false;
    DisplayMode mode{};
    uint32_t sampleType = 0, sampleQuality = 0;
    std::string adapterName;
    std::vector<SampleMode> samples;
    std::vector<DisplayMode> modes;
    std::vector<uint32_t> textureFormats, targetFormats, depthFormats;

    Head() = default;                                                       // 0xb95ac0
    Head(void* focus, void* window, bool full, DisplayMode display)            // 0xb95b60
        : focusWindow(focus), deviceWindow(window), fullscreen(full), mode(display) {}
    Head(const Head&) = default;                                            // 0x436eb0
    Head& operator=(const Head&) = default;                                 // 0xb96ab0
    virtual ~Head() = default;                                              // 0xb95c10
    bool SupportsTarget10() const;                                          // 0xb95ce0
    bool SupportsDepth(uint32_t format) const;                              // 0xb95d10
    bool SupportsTexture12() const;                                         // 0xb95d40
};

struct DeviceContext {
    enum API : uint32_t { None, D3D9, D3D10 };
    API api;
    bool option08 = true;
    uint32_t adapter = 0;
    bool vsync = true, supportsInstancing = false, supportsFloat16 = false;
    uint32_t vertexProfile = 0, pixelProfile = 0, maxPrimitiveCount = 0, maxVertexIndex = 0;
    std::vector<Head> heads;

    explicit DeviceContext(API requested = None) : api(requested) {}         // 0xb95d70
    DeviceContext& operator=(const DeviceContext&) = default;                // 0xb9bbf0
    virtual ~DeviceContext() = default;                                     // 0xb95db0
    unsigned HeadCount() const { return unsigned(heads.size()); }           // 0xb95dc0
    Head& GetHead(unsigned i) { return heads[i]; }                          // 0xb95de0
    const Head& GetHead(unsigned i) const { return heads[i]; }              // 0xb95df0
    void AddHead(const Head& h) { heads.push_back(h); }                     // 0xb95e00, 0xb961a0
};

} // namespace gpg::gal
