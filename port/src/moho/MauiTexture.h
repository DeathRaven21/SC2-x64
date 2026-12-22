#pragma once
#include <cstddef>
#include <memory>
#include <vector>

namespace Moho {
class CD3DBatchTexture;
struct ID3DTextureSheet;

// 0x97cec0 and 0x97bfd0 copy and release both owners. The last byte
// selects the source of the dimensions and binding for this frame.
struct MauiTexture {
    std::shared_ptr<CD3DBatchTexture> batch;
    std::shared_ptr<ID3DTextureSheet> sheet;
    bool direct=false;
    float Width() const;                                                      // 0x97b6b0
    float Height() const;                                                     // 0x97b6f0
};

using MauiTextures=std::vector<MauiTexture>;
void AppendMauiTexture(MauiTextures&,const MauiTexture&);                       // 0x97f950
void InsertMauiTexture(MauiTextures&,std::size_t at,const MauiTexture&);        // 0x97fad0
void InsertMauiTextures(MauiTextures&,std::size_t at,const MauiTextures&);      // 0x980d80
void EraseMauiTextures(MauiTextures&,std::size_t first,std::size_t last);       // 0x97fb40
} // namespace Moho
