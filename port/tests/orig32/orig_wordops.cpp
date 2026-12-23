#include "orig32.h"
#include "../wordops_fixture.h"

namespace wordops {
struct Original {
    static U LowByte(U input) { return Call(0xc8ff10,{input}); }
    static void Empty(U* output) {
        Call(0xaf4350,{P(output),P(output)});
        Call(0xbf6080,{P(output),P(output)});
        Call(0xb2e800,{P(output),P(output)},{P(output)});
        constexpr U plain[]{0xc01520,0xc03060,0xc03070,0xc03080,0xc03090,0xc03110,0xc03360,0xc03370,
                            0xc03380,0xc036d0,0xc036f0,0xc03ff0,0xc04000,0xc04050,
                            0xbf43f0,0xbf4400,0xbf4410,0xbf4420,0xbf4430,0xbf4440,0xbf4450,0xbf4460,
                            0xbf4650,0xbf4660,0xbf47c0,0xbf47d0,0xbf47e0,0xbf4940,0xbf4ad0,0xbf4eb0,
                            0xbf4ec0,0xbf4ee0,0xbf4f10,0xbf5180,0xbf5370,0xbf5cb0,0xbf5cc0,0xbf5cd0,
                            0xbf5da0,0xbf5e00,0xbf5e10,0xbf5e30,0xbf5e40,0xbf5f10,0xbf5f70,
                            0xc905f0,0xc90630,0xc90640};
        for (auto entry:plain) Call(entry,{P(output),P(output)});
        constexpr U unary[]{0xc036c0,0xc03ad0,0xc03d10,0xc03de0,
                            0xbf47b0,0xbf4920,0xbf4ea0,0xbf5170,0xbf5340,0xbf5990,0xbf59d0,0xbf5b30,
                            0xbf5c50};
        for (auto entry:unary) Call(entry,{P(output)},{P(output)});
        for (auto entry:{0xc03d80u,0xbf5c40u}) Call(entry,{P(output)},{P(output),0});
        for (auto entry:{0xbf5f20u,0xbf5fd0u})
            if ((Call(entry,{0,*output})&255)!=(*output>>24)) std::abort();
    }
    static void Store(U* output,U value,U variant) {
        constexpr U reg[]{0xc03700,0xbf4950,0xbf4960,0xbf4980,0xbf53a0,0xbf53e0};
        constexpr U arg[]{0xc03720,0xbf4ef0,0xbf5200,0xbf5460};
        constexpr U indirect[]{0xc03d60,0xc040a0,0xbf5360,0xbf59a0,0xbf5b70,0xbf5df0,0xbf5e20,0xbf5ea0};
        if (variant<6) Call(reg[variant],{P(output),value});
        else if (variant<10) Call(arg[variant-6],{P(output)},{value});
        else if (variant<18) {
            auto entry=indirect[variant-10];
            Call(entry,{0,0});
            Call(entry,{P(output),P(&value)});
        } else Call(0xbf53d0,{P(output)});
    }
    static void Pair(U* output,U first,U bit,bool alternate) {
        if (Call(alternate?0xbf5a80:0xc03390,{P(output),P(&first)},{P(&bit)})!=P(output)) std::abort();
    }
    static void Erase(U* words,U& size,U first,U last,bool clear,bool alternate) {
        U v[]{0,P(words),P(words+size),P(words+31)},it=0;
        if (Call(alternate?0xbf46d0:0xc030a0,{},{P(v),P(&it),P(words+first),P(words+last)})!=P(&it) ||
            it!=P(words+first)) std::abort();
        if (clear) Call(alternate?0xbf4200:0xc02df0,{},{P(v)});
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
        } else if (variant==4 || variant==5) {
            auto p=Call(variant==4?0xbf5c60:0xbf5f80,{P(src+count),0,P(dest),0,0,P(src)});
            if (p!=P(dest+count)) std::abort();
        } else if (variant==6) {
            auto p=Call(0xbf5fe0,{P(src+count),P(dest+count),0,0,0,P(src)});
            if (p!=P(dest)) std::abort();
        } else {
            auto p=Call(variant==3?0xbf6100:0xbf5f30,{count,P(src)},{P(dest),0x431511bbu});
            if (p!=0x431511bbu) std::abort();
        }
    }
    static void Fill(U* dest,U count,U value,U variant) {
        constexpr U aliases[]{0xbf6010,0xbf6090,0xbf60e0,0xbf5c90,0xbf5f50};
        if (variant==5) {
            Call(0xbf5fb0,{0,P(dest+count),P(&value)},{P(dest)});
            return;
        }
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
