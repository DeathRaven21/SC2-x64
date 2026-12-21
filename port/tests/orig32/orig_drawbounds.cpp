#include "classic_locale.h"
#include "../drawbounds_fixture.h"
#include <emmintrin.h>

namespace bounds {
using floats::Bits;
struct Group {
    gpg::Vector4 *start,*end,*limit,*original;
    gpg::Vector4 data[6];
};
static_assert(sizeof(Group)==0x70);

void Test(const Input& t) {
    Print(Call(0x4993a0,{P(&t.box),P(&t.sphere)}));
    Print(float(CallF(0x499490,{},{Bits(t.base),Bits(t.exponent)})));
    Print(CallF(0x499560,{0,P(&t.position)}));
    auto broadcast=reinterpret_cast<__m128 (__cdecl*)(float)>(0x4996d0);
    auto mask=reinterpret_cast<__m128i (__cdecl*)(int,int,int)>(0x4996f0);
    Print(broadcast(t.sphere.radius));
    Print(mask(t.mask[0],t.mask[1],t.mask[2]));
    Print(*reinterpret_cast<gpg::AxisAlignedBox*>(Call(0x499ec0)));
    Print(*reinterpret_cast<gpg::Sphere*>(Call(0x49a350)));
    gpg::Matrix3 m{};
    Call(0x51de30,{P(&m),P(t.rotation)});
    Print(m);
    float box[15]{};
    if (Call(0x49a000,{0,P(t.rotation),P(box),0,P(&t.box)})!=P(box)) std::abort();
    Print(box);
    Group frustum[4]{};
    if (Call(0x49a4a0,{0,0,0,0,0,P(box)},{P(frustum)})!=P(frustum)) std::abort();
    for (auto& group:frustum) {
        if (group.start!=group.data || group.end!=group.data+6) std::abort();
        for (const auto& value:group.data) Print(value);
    }
}
} // namespace bounds

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    Call(0x10671c0);
    Call(0x10671e0);
    Call(0x1064720);
    return bounds::Run(argc,argv);
}
