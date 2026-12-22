#include "NavigationPathLayer.h"
#include <cmath>
#include <cstring>

namespace Moho {
void NavigationPathLayer::Diffuse(unsigned passes,float distance,float scale,float limit) {
    if (!passes || bytes.empty() || distance<0 || !std::isfinite(distance)) return;
    unsigned w=grid.width,h=grid.height;
    std::vector<std::uint8_t> next(bytes.size());
    // 0xb54560. All four samples come from the previous pass. The X+
    // boundary uses the preceding byte, unlike the clamped Z+ sample.
    for (unsigned pass=0;pass<passes;++pass) {
        for (unsigned z=0;z<h;++z) {
            auto row=std::size_t(z)*w;
            for (unsigned x=0;x<w;++x) {
                auto i=row+x;
                auto axis=[&](unsigned p,unsigned count,unsigned stride,float upperEdge,float lowerEdge) {
                    float high=float(p)+distance,low=float(p)-distance;
                    float upper=upperEdge,lower=lowerEdge;
                    if (high<float(count-1)) {
                        auto a=unsigned(high);
                        auto j=i+std::size_t(a-p)*stride;
                        float v=bytes[j];
                        upper=(float(bytes[j+stride])-v)*(high-float(a))+v;
                    }
                    if (low>0) {
                        auto a=unsigned(std::ceil(low));
                        auto j=i-std::size_t(p-a)*stride;
                        float v=bytes[j];
                        lower=(v-float(bytes[j-stride]))*(low-float(a))+v;
                    }
                    return lower+(upper+float(bytes[i])*-2.f);
                };
                float dx=axis(x,w,1,bytes[i?i-1:0],bytes[row]);
                float dz=axis(z,h,w,bytes[std::size_t(h-1)*w+x],bytes[x]);
                float add=(dz+dx)*scale;
                if (!(add>0)) { next[i]=bytes[i];continue; }
                float sum=bytes[i]+add;
                float value=limit>sum ? sum:limit;
                next[i]=value>=-0x1p31f && value<0x1p31f ? std::uint8_t(int(value)):0;
            }
        }
        std::memcpy(bytes.data(),next.data(),bytes.size());
    }
}
} // namespace Moho
