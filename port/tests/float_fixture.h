#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
namespace floats {
inline uint32_t Bits(float v) { uint32_t b; std::memcpy(&b,&v,4); return b; }
inline float FromBits(uint32_t b) { float v; std::memcpy(&v,&b,4); return v; }
struct Random {
    unsigned seed;
    unsigned Next() {
        seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
        return seed;
    }
    float Value() { return (int(Next()%2000001)-1000000)/1234.5f; }
    float Finite() { return FromBits(Next() & 0xfeffffffu); }
};
template<class T>
void Print(const T& value) {
    static_assert(sizeof(T)%4 == 0);
    unsigned words[sizeof(T)/4];
    std::memcpy(words,&value,sizeof value);
    static const char digits[] = "0123456789abcdef";
    char text[sizeof(words)*2+1];
    unsigned k = 0;
    for (unsigned x : words)
        for (int i = 28; i >= 0; i -= 4) text[k++] = digits[(x>>i)&15];
    text[k] = ' ';
    std::fwrite(text,1,k+1,stdout);
}
}
