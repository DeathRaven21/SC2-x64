#include "gpg/Display.h"
#include <algorithm>

namespace gpg::gal {

bool Head::SupportsTarget10() const { // 0xb95ce0
    return std::find(targetFormats.begin(), targetFormats.end(), 10u) != targetFormats.end();
}
bool Head::SupportsDepth(uint32_t format) const { // 0xb95d10
    return std::find(depthFormats.begin(), depthFormats.end(), format) != depthFormats.end();
}
bool Head::SupportsTexture12() const { // 0xb95d40
    return std::find(textureFormats.begin(), textureFormats.end(), 12u) != textureFormats.end();
}

} // namespace gpg::gal
