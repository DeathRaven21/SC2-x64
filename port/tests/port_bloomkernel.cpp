#include "bloomkernel_fixture.h"
#include "../src/moho/BloomPass.h"

namespace bloomkernel {
using namespace Moho;
namespace post=draw::post;
struct Native {
    static void CheckKernel(float x,float y,float sigma,U width,U height,float gain) {
        Print(double(post::GaussianWeight(x,y,sigma)));
        Print(post::Gaussian13(width,height,gain));
        Print(post::Downsample3x3(width,height));
        Print(post::Downsample4x4(width,height));
        Print(post::Downsample8(width,height));
    }
    static void Defines(U i,U n) {
        ShaderDefines values;
        for (U j=0;j<n;++j) values.emplace_back(Name(i+j),Value(i+j));
        do {
            auto capacity=values.capacity();
            PopShaderDefine(values);
            Print(U(values.size()));
            Check(capacity==values.capacity());
            for (U j=0;j<values.size();++j)
                Check(values[j].first==Name(i+j) && values[j].second==Value(i+j));
        } while (n--);
    }
};
} // namespace bloomkernel
int main(int argc,char** argv) {
    return bloomkernel::Run<bloomkernel::Native>(argc,argv);
}
