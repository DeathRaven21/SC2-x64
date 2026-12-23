#pragma once
#include <cstdint>
#include <functional>

namespace Moho {
// SteamConnObject::OnConnected tests the same three app IDs to decide
// whether the title can offer the DLC switch. The skirmish setup code
// (0xac16f0) keeps the two map packs distinct.
class SteamMapPacks {
    bool fourth=false,fifth=false;
public:
    using Installed=std::function<bool(std::uint32_t)>;
    static SteamMapPacks Query(const Installed& installed) {
        SteamMapPacks result;
        if (installed) {
            result.fourth=installed(40135) || installed(40125);
            result.fifth=installed(40136);
        }
        return result;
    }
    bool Available() const { return fourth || fifth; }
    bool Contains(int pack) const {
        if (pack==4) return fourth;
        if (pack==5) return fifth;
        return pack>=0 && pack<=3;
    }
};
} // namespace Moho
