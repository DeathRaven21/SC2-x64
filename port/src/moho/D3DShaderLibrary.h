#pragma once
#include "ShaderCache.h"

namespace Moho {

class CD3DShaderLibrary : public ShaderCache {
    void CreateStage(IDirect3DDevice9*,Variant&,bool pixel,bool readTable);
protected:
    bool Compile(Variant&,bool fromCache) override;                           // 0x462d80
    void Activate(Variant&) override;                                         // 0x463460
    bool Collect(Variant&,ID3DXConstantTable*,bool pixel);                    // 0x463940
public:
    explicit CD3DShaderLibrary(const char* path) { Initialize(path); }
};

} // namespace Moho
