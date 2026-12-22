#include "MauiTexture.h"
#include "BatchTexture.h"
#include "D3DResources.h"
#include "SimVectorCount.h"
#include <algorithm>

namespace Moho {
float MauiTexture::Width() const {
    if (direct) return sheet?sheet->GetSize().x:0.f;
    return batch?float(batch->width):0.f;
}
float MauiTexture::Height() const {
    if (direct) return sheet?sheet->GetSize().y:0.f;
    return batch?float(batch->height):0.f;
}

namespace {
void Grow(MauiTextures& textures,std::size_t n) {
    constexpr auto limit=0xffffffffu/20;
    SimVectorCount<20>(n);
    const auto needed=SimVectorCount<20>(textures.size()+n);
    const auto capacity=textures.capacity();
    if (needed<=capacity) return;
    const auto growth=capacity+capacity/2;
    textures.reserve(growth<=limit?std::max(needed,growth):needed);
}
} // namespace

void AppendMauiTexture(MauiTextures& textures,const MauiTexture& source) {
    if (textures.size()==textures.capacity()) InsertMauiTexture(textures,textures.size(),source);
    else textures.push_back(source);
}

void InsertMauiTexture(MauiTextures& textures,std::size_t at,const MauiTexture& source) {
    if (at>textures.size()) throw std::out_of_range("Maui texture index");
    // The source can be an element of this vector. Save both owners before
    // a shift or reallocation can overwrite the source slot.
    MauiTexture copy(source);
    Grow(textures,1);
    textures.insert(textures.begin()+at,std::move(copy));
}

void InsertMauiTextures(MauiTextures& textures,std::size_t at,const MauiTextures& source) {
    if (at>textures.size()) throw std::out_of_range("Maui texture index");
    if (&textures==&source) {
        MauiTextures copy(source);
        InsertMauiTextures(textures,at,copy);
        return;
    }
    Grow(textures,source.size());
    textures.insert(textures.begin()+at,source.begin(),source.end());
}

void EraseMauiTextures(MauiTextures& textures,std::size_t first,std::size_t last) {
    if (first>last || last>textures.size()) throw std::out_of_range("Maui texture range");
    textures.erase(textures.begin()+first,textures.begin()+last);
}
} // namespace Moho
