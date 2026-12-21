#pragma once
#include "CountedObject.h"
#include "D3DResources.h"
#include <functional>
#include <string>
#include <vector>

namespace Moho {

bool IncrementTextureName(std::string& name);           // 0x426b90
float FloatRemainder(float value, float modulus);        // 0x429140
float FloatModulo(float value, float modulus);           // 0x429160

class CAnimTexture final : public CountedObject {
public:
    using Frame = std::shared_ptr<ID3DTextureSheet>;
    using Exists = std::function<bool(const char*, bool)>;
    static CountedPtr<CAnimTexture> Get(const char* name, ID3DDeviceResources&, const Exists&); // 0x426e10
    ~CAnimTexture() override;                            // 0x426d50
    CAnimTexture(const CAnimTexture&) = delete;
    CAnimTexture& operator=(const CAnimTexture&) = delete;

    const std::string& Name() const { return mName; }
    std::size_t FrameCount() const { return mFrames.size(); }
    Frame GetFrame(float position) const;               // 0x4271c0

private:
    CAnimTexture(const char* name, ID3DDeviceResources&, const Exists&); // 0x426ce0
    std::vector<Frame> mFrames;                          // x86 +0x08
    std::string mName;                                   // +0x18
};

} // namespace Moho
