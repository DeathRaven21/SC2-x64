#include "orig32.h"
#include "../wordops_fixture.h"

namespace wordops {
struct Original {
    static void Empty(U* output) {
        Call(0xaf4350,{P(output),P(output)});
        Call(0xbf6080,{P(output),P(output)});
        Call(0xb2e800,{P(output),P(output)},{P(output)});
        constexpr U plain[]{0xc01520,0xc03060,0xc03070,0xc03080,0xc03090,0xc03110,0xc03360,0xc03370,
                            0xc03380,0xc036d0,0xc036f0,0xc03ff0,0xc04000,0xc04050};
        for (auto entry:plain) Call(entry,{P(output),P(output)});
        constexpr U unary[]{0xc036c0,0xc03ad0,0xc03d10,0xc03de0};
        for (auto entry:unary) Call(entry,{P(output)},{P(output)});
        Call(0xc03d80,{P(output)},{P(output),0});
    }
    static void Store(U* output,U value,U variant) {
        if (variant==0) Call(0xc03700,{P(output),value});
        else if (variant==1) Call(0xc03720,{P(output)},{value});
        else {
            auto entry=variant==2?0xc03d60u:0xc040a0u;
            Call(entry,{0,0});
            Call(entry,{P(output),P(&value)});
        }
    }
    static void Pair(U* output,U first,U bit) {
        if (Call(0xc03390,{P(output),P(&first)},{P(&bit)})!=P(output)) std::abort();
    }
    static void Erase(U* words,U& size,U first,U last,bool clear) {
        U v[]{0,P(words),P(words+size),P(words+31)},it=0;
        if (Call(0xc030a0,{},{P(v),P(&it),P(words+first),P(words+last)})!=P(&it) ||
            it!=P(words+first)) std::abort();
        if (clear) Call(0xc02df0,{},{P(v)});
        if (v[1]!=P(words) || v[3]!=P(words+31)) std::abort();
        size=(v[2]-v[1])/4;
    }
    static void Copy(U* dest,const U* src,U count,U variant) {
        if (variant<2) {
            auto p=Call(variant?0xbf60b0:0xbf6030,{P(src+count),0,P(dest),0,0,P(src)});
            if (p!=P(dest+count)) std::abort();
        } else if (variant==2) {
            auto p=Call(0xbf6060,{count,P(src),0,0,P(dest)});
            if (p!=P(dest)) std::abort();
        } else {
            auto p=Call(0xbf6100,{count,P(src)},{P(dest),0x431511bbu});
            if (p!=0x431511bbu) std::abort();
        }
    }
    static void Fill(U* dest,U count,U value,U variant) {
        constexpr U aliases[]{0xbf6010,0xbf6090,0xbf60e0};
        Call(aliases[variant],{count,0,P(&value)},{P(dest)});
    }
    static void Assign(U* output,U value) {
        if (Call(0xb2e830,{P(output)},{value})!=P(output)) std::abort();
    }
};
} // namespace wordops

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return wordops::Run<wordops::Original>(argc,argv);
}