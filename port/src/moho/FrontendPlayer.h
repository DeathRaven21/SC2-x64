#pragma once
#include <gpg/ByteString.h>
#include <cstdint>
#include <functional>
#include <string>

namespace Moho {
class CUserPrefs;

struct FrontendPlayer {
    bool platform=false;                                                     // +0x359
    std::function<std::uint64_t()> userID;
    std::function<std::string(std::uint64_t)> displayName;
    const CUserPrefs* prefs=nullptr;

    gpg::ByteString PlatformName() const;                                     // 0xb02e40
    std::string Name() const;                                                 // 0xc4ae70
};
} // namespace Moho
