#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>

namespace unitcommand {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline U Bits(float f) { U u; std::memcpy(&u,&f,4); return u; }
inline float Float(U u) { float f; std::memcpy(&f,&u,4); return f; }
inline void Word(U x) { std::printf("%08x",x); }
template<class Driver>
int Cases(unsigned count,const char* path) {
    Driver::Init();
    FILE* f=std::fopen(path,"w+b");
    Check(f);
    Driver::Save(f,count);
    std::rewind(f);
    for (int c;(c=std::fgetc(f))!=EOF;) std::printf("%02x",c);
    std::puts("");
    std::rewind(f);
    Driver::Load(f,count);
    Check(std::fgetc(f)==EOF);
    std::fclose(f);
    std::remove(path);
    Driver::Finish();
    return 0;
}
inline U Code(U i) { return i<51 ? i : i==51 ? ~0u : i*747796405u; }
inline U Element(U i,U j) {
    return (i&7)==0 ? (0x7f800001u|(j<<15)) : i*2654435761u+0x95b54783u*j;
}
} // namespace unitcommand
