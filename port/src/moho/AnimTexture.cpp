#include "AnimTexture.h"
#include <cmath>
#include <map>

namespace Moho {
namespace {
auto& Animations() {
    // The original map at 0x18ccacc borrows each entry from the owning
    // CountedPtr instances. Dropping the final reference evicts the key.
    static std::map<std::string, CAnimTexture*> cache;
    return cache;
}
}

bool IncrementTextureName(std::string& name) {
    auto i = name.find_last_of("0123456789");
    if (i == std::string::npos || (i + 1 < name.size() && name[i + 1] != '.')) return false;
    for (;;) {
        char& c = name[i];
        if (c < '0' || c > '9') break;
        if (c != '9') {
            ++c;
            break;
        }
        c = '0';
        if (!i) break;
        --i;
    }
    return true;
}

CountedPtr<CAnimTexture> CAnimTexture::Get(const char* name, ID3DDeviceResources& resources,
                                           const Exists& exists) {
    auto& cache = Animations();
    auto entry = cache.find(name);
    if (entry != cache.end()) return CountedPtr<CAnimTexture>(entry->second);
    CountedPtr<CAnimTexture> result(new CAnimTexture(name, resources, exists));
    cache[result->mName] = result.get();
    return result;
}

CAnimTexture::CAnimTexture(const char* name, ID3DDeviceResources& resources, const Exists& exists)
    : mName(name) {
    std::string next = mName; // 0x426f40
    do {
        mFrames.push_back(resources.LoadTexture(next.c_str(), nullptr, true));
        if (!IncrementTextureName(next)) break;
        // A complete numeric cycle would otherwise reload the first frame
        // forever when every file in the sequence is present.
    } while (exists(next.c_str(), false) && next != mName);
}

CAnimTexture::~CAnimTexture() {
    Animations().erase(mName);
}

float FloatRemainder(float value, float modulus) {
    // The x87 CRT normalizes a zero dividend to +0 but keeps -0 for
    // exact negative multiples of the divisor.
    float result = std::fmod(value, modulus);
    return value == 0 && result == 0 ? 0.f : result;
}
float FloatModulo(float value, float modulus) {
    float r = FloatRemainder(value, modulus);
    if ((r < 0) != (modulus < 0)) r += modulus;
    return r;
}

CAnimTexture::Frame CAnimTexture::GetFrame(float position) const {
    if (mFrames.empty()) return {};
    float index = std::floor(FloatModulo(position, static_cast<float>(mFrames.size())));
    if (!(index >= 0 && index < mFrames.size())) return {};
    return mFrames[static_cast<std::size_t>(index)];
}

} // namespace Moho
