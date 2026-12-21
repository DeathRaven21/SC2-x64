#include "float_fixture.h"
namespace hashfixture {
static int Run(unsigned count) {
    floats::Random gen{0xed5ef0};
    char text[512]{};
    for (unsigned i=0;i<count;++i) {
        unsigned n=i%sizeof(text);
        for (unsigned j=0;j<n;++j) text[j]=char(gen.Next());
        auto capacity=1u<<(gen.Next()%25);
        unsigned bits=(i&1) ? gen.Next() : floats::Bits(gen.Value());
        std::printf("%08x %08x\n",StringHash(text,n),NumberHash(bits,capacity));
    }
    return 0;
}
}
