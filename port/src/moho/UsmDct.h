#pragma once
#include <array>
#include <cmath>

namespace Moho::usm {
// Sofdec streams in the PC game change quantizers between pictures.
// Decode the magnitude before applying the sign (0xfacad0, 0xfb3f80).
// Right shifting a signed negative product rounds the wrong way.
inline int Dequantize(int level,bool intra,int scale,int weight) {
    int magnitude=(2*std::abs(level)+(intra ? 0 : 1))*scale*weight/16;
    if (magnitude) magnitude=(magnitude-1)|1;
    return level<0 ? -magnitude : magnitude;
}

// The PC movie decoder uses a floating-point, separable scaled IDCT
// (0xf7a300, 0xf7a490, 0xf7a810). The DC shortcut rounds ties away from zero.
// Blocks with AC terms instead round after both passes, ties to even.
inline int DC(int v) {
    return v<0 ? -((4-v)>>3) : ((v+4)>>3);
}

namespace dct {
// Vertical and horizontal weights. Round the product to binary32 once.
constexpr std::array<float,64> Weights() {
    // cos(k*pi/16)/2 for k>0, 1/sqrt(8) for k=0.
    constexpr double c[]={
        .3535533905932738,.4903926402016152,.46193976625564337,.4157348061512726,
        .3535533905932738,.2777851165098011,.1913417161825449,.09754516100806414
    };
    std::array<float,64> w{};
    for (int i=0;i<64;++i) w[i]=float(c[i/8]*c[i%8]);
    return w;
}

// One pass of the scaled eight-point Arai, Agui and Nakajima transform.
// Use the same order in both passes so the final rounding is reproducible.
template<int step>
inline void Transform(float* v) {
    constexpr float root2=1.41421356f;
    float a=v[0]+v[4*step],b=v[0]-v[4*step];
    float c=v[2*step]+v[6*step],d=(v[2*step]-v[6*step])*root2-c;
    float p=v[step]+v[7*step],q=v[step]-v[7*step];
    float r=v[3*step]+v[5*step],s=v[5*step]-v[3*step];
    float rotate=(s-q)*.765366865f;
    float even[]={a+c,b+d,b-d,a-c};
    float o0=p+r;
    float o1=(q*1.0823922f-rotate)-o0;
    float o2=(p-r)*root2-o1;
    float o3=(s*2.613126f-rotate)-o2;
    float odd[]={o0,o1,o2,o3};
    for (int i=0;i<4;++i) {
        v[step*i]=even[i]+odd[i];
        v[step*(7-i)]=even[i]-odd[i];
    }
}
} // namespace dct

inline void InverseDCT(int* block) {
    static constexpr auto weights=dct::Weights();
    float work[64];
    for (int i=0;i<64;++i) work[i]=float(block[i])*weights[i];
    for (int i=0;i<8;++i) dct::Transform<1>(work+i*8);
    for (int i=0;i<8;++i) dct::Transform<8>(work+i);
    for (int i=0;i<64;++i) block[i]=int(std::nearbyint(work[i]));
}
} // namespace Moho::usm
