#include "PrefetchSet.h"
#include "BatchFactory.h"
#include "D3DTextureResource.h"

namespace Moho {
void RegisterTexturePrefetchTypes() {
    RegisterD3DTextureTypes();
    BATCHTEXTURE_RegisterReflection();
    RegisterPrefetchType("d3d_textures",gpg::RTYPE_Of<RD3DTextureResource>());         // 0x1063d90
    RegisterPrefetchType("d3d_deferredtextures",gpg::RTYPE_Of<RD3DDeferredTextureResource>()); // 0x1063de0
    RegisterPrefetchType("batch_textures",gpg::RTYPE_Of<SBatchTextureData>());         // 0x1063f80
}
} // namespace Moho
