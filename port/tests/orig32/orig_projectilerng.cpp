#include "orig32.h"
#include <float.h>
#include <initializer_list>
#include "../projectilerng_fixture.h"

namespace projectile {
using U=uint32_t;
struct Original {
    unsigned char shot[0x280]{};
    struct StreamState { U words[624],index; float spare; bool valid; } random{};
    static_assert(sizeof(StreamState)==0x9cc);
    void Init(U seed) {
        random.spare=0;
        Call(0x411510,{seed,0,P(&random)});
    }
    void Draw(const Input& f) {
        std::memcpy(shot+0x1d8,f.values,16);
        std::memcpy(shot+0x1fc,f.values+4,96);
        float v[3]{};
        for (U fn:{0x5792c0u,0x5793e0u}) {
            if (Call(fn,{0,0,0,0,P(shot),P(v)},{P(&random)})!=P(v)) std::abort();
            floats::Print(v);
        }
        for (U fn:{0x579500u,0x579560u,0x5795c0u,0x579620u,0x579680u,0x5796e0u,0x579740u})
            floats::Print(CallF(fn,{0,0,P(&random),0,P(shot)}));
        if (Call(0x5797a0,{P(&random),0,0,0,0,P(v)},{P(shot)})!=P(v)) std::abort();
        floats::Print(v);
    }
    void Stream(bool full) {
        floats::Print(random.index);
        floats::Print(random.spare);
        floats::Print(int(random.valid));
        if (full) floats::Print(random.words);
    }
};
} // namespace projectile
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    const int count=argc>1 ? std::atoi(argv[1]) : 8192;
    _controlfp(_PC_53,_MCW_PC);
    projectile::Run<projectile::Original>(count);
    _controlfp(_PC_24,_MCW_PC);
    return projectile::Run<projectile::Original>(count);
}
