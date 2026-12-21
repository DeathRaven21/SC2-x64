#include "orig32.h"
#include "../weaponvelocity_fixture.h"

namespace weaponvelocity {
struct Original {
    struct StreamState { uint32_t words[624],index; float spare; bool valid; } random{};
    static_assert(sizeof(StreamState)==0x9cc);
    uint32_t weapon[0x3c0/4]{};
    void Init(unsigned seed) {
        random.spare=0;
        Call(0x411510,{seed,0,P(&random)});
    }
    double Draw(float speed,float spread,float limit,float distance,bool vary) {
        weapon[0xe8/4]=floats::Bits(speed);
        weapon[0xec/4]=floats::Bits(spread);
        weapon[0xf0/4]=floats::Bits(limit);
        return CallF(0x5a8920,{vary ? P(&random) : 0,0,0,0,0,P(weapon)},{floats::Bits(distance)});
    }
    void Stream(bool full) {
        floats::Print(random.index);
        floats::Print(random.spare);
        floats::Print(int(random.valid));
        if (full) floats::Print(random.words);
    }
};
} // namespace weaponvelocity
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return weaponvelocity::Run<weaponvelocity::Original>(argc>1 ? std::atoi(argv[1]) : 8192);
}
