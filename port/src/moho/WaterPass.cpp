#include "WaterPass.h"
#include "gpg/MatrixMultiply.h"
#include <cmath>

namespace Moho::draw::water {
Kernel Gaussian(unsigned width,unsigned height,float sigma,float angle,
                float multiplier,float spacing) {
    Kernel out{};
    if (!width || !height || sigma==0) return out;
    using Wide=long double;
    float dx=float(Wide(float(Cosine(angle)))/width*spacing);
    float dy=float(Wide(float(Sine(angle)))/height*spacing);
    float variance=sigma*sigma;
    Wide k=1/std::sqrt(Wide(variance)*6.28318548f);
    out[0]={float(k*multiplier),0,0,1};
    for (unsigned i=1;i<=7;++i) {
        float weight=float(std::exp(-Wide(i*i)/(variance*2.f))*k*multiplier);
        out[i]={weight,dx*i,dy*i,1};
        out[i+7]={weight,-dx*i,-dy*i,1};
    }
    return out;
}

void Reflection::Set(const Camera& main,bool water,float waterElevation,float level) {
    elevation=water?(level>0?level:waterElevation):-10000.f;
    auto matrix=main.matrices.view;
    for (unsigned j=0;j<4;++j) {
        auto& m=matrix.row;
        m[3][j]=(m[2][j]+m[0][j])*0.f+m[1][j]*(elevation*2.f)+m[3][j];
        m[1][j]=-m[1][j];
    }
    view.Update({{1,0,0,0},{}},gpg::gal::MultiplyMatrices(matrix,main.matrices.projection));
}
} // namespace Moho::draw::water
