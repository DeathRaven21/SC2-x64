#include "ShadowMap.h"

namespace Moho::draw::shadow {
void MapLayout::Select(const gpg::gal::Head& head,int fidelity) {
    quality=Quality::Select(fidelity);
    unsigned size=unsigned(quality.size);
    unsigned format=3;
    if (head.SupportsDepth(6)) format=6;
    else if (head.SupportsDepth(4)) format=4;
    stencil=format==3;
    depth={size,size,format};
    depth.asTexture=!head.depthFormats.empty();
    // The hardware path uses the NULL fourcc when possible. The fallback
    // writes the comparison values into a G16R16 texture.
    color={size,size,depth.asTexture ? (head.SupportsTarget10()?10u:6u) : 7u};
    color.asTexture=!depth.asTexture;
    float h=.5f/size;
    offsets={{{-h,-h,1,1},{h,-h,1,1},{h,h,1,1},{-h,h,1,1}}};
}
} // namespace Moho::draw::shadow
