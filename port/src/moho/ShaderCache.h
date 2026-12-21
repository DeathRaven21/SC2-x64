#pragma once
#include "ShaderPrograms.h"
#include "gpg/MemBuffer.h"

namespace Moho {

// Source filenames and hashes are shared by all cached permutations.
// Buffers from disk stay alive until the D3D shader pair is needed.
class ShaderCache : public ShaderPrograms {
protected:
    using Digest=std::array<uint8_t,16>;
    std::string mGlobalFile;                                                 // +0x00
    Digest mGlobalDigest{};                                                   // +0x1c
    std::map<std::string,Digest,ShaderNameLess> mFiles;                       // +0x2c

    virtual void LoadPresets(const std::string&);
    void Initialize(const char* path);                                        // 0x45fd90
    static Digest Hash(const gpg::MemBuffer<char>&);
    static bool ValidCache(const std::string&);                               // 0x465ea0
    bool ReadCache(gpg::Stream&,uint32_t byteCount);
public:
    void Load() override;                                                     // 0x461de0
};
} // namespace Moho
