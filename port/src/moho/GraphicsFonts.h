#pragma once
#include "gpg/MemBuffer.h"
#include <array>
#include <string>
#include <vector>

namespace Moho {

// File operations performed through the game's virtual file system.
struct DiskFileInfo;
struct GraphicsFontFiles {
    virtual ~GraphicsFontFiles() = default;
    virtual std::vector<std::string> List(const char* root,const char* pattern,bool recurse) = 0; // +0x18
    virtual std::string Resolve(const char* name,DiskFileInfo* info) = 0;                // +0x0c
    virtual gpg::MemBuffer<char> Read(const char* path) = 0;                     // 0x475220
};

// The caller supplies the original per-build material. No game data is
// compiled into this unit. The font callback borrows its bytes for one call.
using FontDecodeMaterial = std::array<char,42>;
using FontRegistrar = void (*)(void* bytes,unsigned length);
void LoadGraphicsFonts(GraphicsFontFiles&, const FontDecodeMaterial&, FontRegistrar = nullptr);

} // namespace Moho
