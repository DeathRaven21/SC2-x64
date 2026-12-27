#pragma once
#include <cstdint>
#include <functional>
#include <filesystem>

namespace Moho {
// SteamConnObject::OnConnected tests the same three app IDs to decide
// whether the title can offer the DLC switch. The skirmish setup code
// (0xac16f0) keeps the two map packs distinct.
class SteamMapPacks {
    bool fourth=false,fifth=false;
public:
    using Installed=std::function<bool(std::uint32_t)>;
    // Portable builds use the player's installed game data. The title
    // only offers Infinite War when its scripts, maps and shared art are
    // all present. StockGameData checks the mounted packages and scripts.
    static SteamMapPacks FromArchives(const std::filesystem::path& data) {
        namespace fs=std::filesystem;
        std::error_code ec;
        for (const char* name:{"z_lua_dlc1.scd","z_dlc1.scd","z_dlc1_map_shared.scd"}) {
            auto file=data/name;
            if (!fs::is_regular_file(fs::symlink_status(file,ec)) || !fs::file_size(file,ec) || ec)
                return {};
        }
        SteamMapPacks packs;
        packs.fourth=true;
        return packs;
    }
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
