#include "statvalues.h"
#include <array>
#include <cstdio>
#include <cstdlib>

using U=uint32_t;
struct Owned {
    U* vtable;
    unsigned count;
    static void __thiscall Destroy(Owned* value,unsigned flags) {
        if (flags!=1) std::abort();
        ++value->count;
    }
};
static void Test(const void* bytes,unsigned size,unsigned word,bool present) {
    alignas(8) U context[24]{};
    if (Call(0x46fc40,{P(context)},{P(bytes),size})!=P(context)) std::abort();
    std::array<U,4> digest{};
    Call(0xb7fcd0,{0,0,0,0,P(context),P(digest.data())});
    auto other=digest;
    if (word<4) ++other[word];
    U different=Call(0x46fbd0,{P(other.data()),P(digest.data())});
    U vtable[]{P(reinterpret_cast<void*>(&Owned::Destroy))};
    Owned value{vtable,0};
    Owned* owner=present ? &value : nullptr;
    Call(0x46fc00,{P(&owner)});
    stats32::Text text{};
    Call(0xb7f320,{},{P(digest.data()),P(&text)});
    std::printf("%u %u %u %s\n",context[20],value.count,different,stats32::Take(text).c_str());
}

#include "../md5wrap_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Run(argc>1 ? std::atoi(argv[1]) : 4096);
}
