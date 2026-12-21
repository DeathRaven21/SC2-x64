#include "orig32.h"
#include <array>
#include <cstddef>

struct Decoder {
    using Block=std::array<std::uint8_t,8>;
    uint32_t vtable;
    Block key1{},key2{};
    uint8_t* data;
    uint32_t capacity,size;
    bool owned,unused,padding,chaining;
    unsigned passes;

    Decoder() { Call(0x434a00,{P(this)}); }
    ~Decoder() {
        if (padding) Call(0x434a30,{0,P(this)});
        else Call(0x434b30,{0,P(this)},{0});
    }
    void SetBuffer(uint8_t* bytes,size_t length) {
        data=bytes;
        capacity=length;
        owned=false;
    }
    bool Decode(const std::uint8_t* source,size_t length) {
        return (Call(0x435a00,{},{P(this),P(source),length})&255)!=0;
    }
    const uint8_t* Data() const { return data; }
    unsigned Size() const { return size; }
    unsigned Capacity() const { return capacity; }
};
static_assert(sizeof(Decoder)==0x28);
#include "../des_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Exercise(argc>1?std::atoi(argv[1]):2000);
}
