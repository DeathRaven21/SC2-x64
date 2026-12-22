#pragma once
#include "gpg/MemBuffer.h"
#include <cstdint>
#include <functional>

namespace Moho {
struct FrontendPlayer;
struct SteamAvatarSource {
    using Id=std::uint64_t;
    std::function<int(Id,int)> avatar;
    std::function<bool(int,unsigned&,unsigned&)> dimensions;
    std::function<bool(int,char*,int)> rgba;

    bool Load(const FrontendPlayer&,Id,gpg::MemBuffer<char>&,
              unsigned& width,unsigned& height) const;                       // 0xb06390
};
} // namespace Moho
