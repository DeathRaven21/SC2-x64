#pragma once
#include "mapdata_fixture.h"
#include <array>

namespace worldinfo {
using namespace mapdata;
using gpg::Vector4;
using Block=std::array<float,9>;

template<class World>
int Run(int argc,char** argv) {
    bool real=argc>1 && !std::strcmp(argv[1],"--maps");
    if (real) _setmode(_fileno(stdin),_O_BINARY);
    unsigned count=argc>1?unsigned(std::atoi(argv[1])):2048;
    Reader reader;
    floats::Random rng{0xa954e0};
    for (unsigned i=0;real || i<count;++i) {
        if (real) {
            if (!reader.Input()) break;
        } else {
            Bytes raw(512,0);
            Put(raw,0,17);
            for (unsigned k=4;k<raw.size();k+=4) Put(raw,k,Bits(rng.Value()));
            Put(raw,0x30,i%3?0:0x100);
            for (unsigned k=0;k<3;++k) Put(raw,0x1e0+4*k,i&(1u<<k));
            if (!(i%4)) {
                Put(raw,0x158,Bits(-1.e-6f));
                Put(raw,0x15c,Bits(.5e-6f));
                Put(raw,0x160,0);
            }
            if (!(i%7)) { Put(raw,0x1f0,0);Put(raw,0x1f4,0); }
            if (!(i%11)) { Put(raw,4,0);Put(raw,8,0);Put(raw,12,0); }
            if (!(i%13)) { Put(raw,0xcc,0);Put(raw,0xd0,Bits(-0.f)); }
            if (!(i%17)) Put(raw,0xd4,0);
            reader.Pack(raw,{});
        }
        File file(reader);
        std::int64_t ticks=0;
        U bytes=0;
        Check(!file.Load("info",ticks,bytes) && file.Count()==1 && file.Size(0)>=508);
        World world(file);
        world.PrintState();
        Block a{},b{};
        for (auto& v:a) v=rng.Value();
        for (auto& v:b) v=rng.Value();
        Vector4 sun{a[0],a[1],a[2],a[3]},shadow{b[0],b[1],b[2],b[3]};
        Vector3 dir{a[4],a[5],a[6]};
        if (!(i%8)) dir={};
        world.Set(a,b,sun,shadow,dir,i%2);
        world.PrintState();
        for (auto rect:{Rect2i{1,3,39,41},Rect2i{-10,15,75,96},Rect2i{0,0,0,0}}) {
            world.Playable(rect);
            for (auto p:{Vector3{1,0,3},Vector3{39,999,41},Vector3{39.01f,0,37},
                         Vector3{.999f,0,3},Vector3{32,0,42},Vector3{32,0,2},Vector3{64,0,64}})
                world.Test(p);
        }
        std::putchar('\n');
        if (real) std::fflush(stdout);
    }
    return 0;
}
} // namespace worldinfo
