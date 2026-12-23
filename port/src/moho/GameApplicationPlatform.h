#pragma once
#include <array>
#include <cstdint>
#include <functional>

namespace Moho {
class CommandLine;

// These PC options operate only through services supplied by the launcher.
// Saved key settings remain unchanged while the game suppresses hotkeys.
struct GameApplicationPlatform {
    using Word=std::uint32_t;
    std::array<Word,2> sticky{8,0},toggle{8,0};
    std::array<Word,6> filter{24,0,0,0,0,0};
    std::function<void(Word action,Word bytes,const Word* settings)> apply;
    std::function<int(int index)> metric;
    std::function<Word(const wchar_t* value,wchar_t* path,Word size)> expand;
    std::function<Word(const wchar_t* path)> attributes;
    std::function<std::int32_t(const wchar_t* verb,const wchar_t* path,int show)> open;

    void ApplyKeys(bool restore) const;                                         // 0xca2430
    bool ReturnToMediaCenter(const CommandLine&) const;                         // 0xca2520
};
} // namespace Moho
