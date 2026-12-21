#include "float_fixture.h"
#include <array>

using Byte=std::uint8_t;
static void Decode(Decoder& d,const Byte* bytes,unsigned n) {
    bool ok=d.Decode(bytes,n);
    std::printf("%d %u %u ",int(ok),unsigned(d.Size()),unsigned(d.Capacity()));
    for (unsigned i=0;i<d.Capacity();++i) std::printf("%02x",unsigned(d.Data()[i]));
    std::putchar('\n');
}
static int Exercise(unsigned count) {
    floats::Random rng{0x435a00};
    for (unsigned k=0;k<count;++k) {
        std::array<Byte,80> input,storage;
        storage.fill(0xcc);
        for (auto& b:input) b=Byte(rng.Next());
        Decoder d;
        for (auto& b:d.key1) b=Byte(rng.Next());
        for (auto& b:d.key2) b=Byte(rng.Next());
        if (!d.chaining || !d.padding || d.passes!=3 || d.Data() || d.Size() || d.Capacity()) return 3;
        d.chaining=(k&1)!=0;
        d.padding=(k&2)!=0;
        d.passes=1+(k/4)%3;
        if (k%7==0) d.SetBuffer(storage.data(),8*(1+rng.Next()%10));
        Decode(d,input.data(),16+rng.Next()%65);
        Decode(d,input.data(),16);
        Decode(d,input.data(),80);

        // Select an IV for each valid padding length and two malformed
        // variants. The original ignores a mismatch on the first byte.
        if (k<72) {
            Decoder c;
            c.key1=d.key1;
            c.key2=d.key2;
            c.passes=d.passes;
            c.padding=false;
            input.fill(0);
            if (!c.Decode(input.data(),16)) return 4;
            unsigned pad=1+k%8;
            for (unsigned i=8-pad;i<8;++i) input[i]=c.Data()[i]^Byte(pad);
            if (k%3==1) input[8-pad]^=0x40;
            if (k%3==2 && pad>1) input[6]^=0x40;
            c.padding=true;
            Decode(c,input.data(),16);
        }
    }
    return 0;
}
