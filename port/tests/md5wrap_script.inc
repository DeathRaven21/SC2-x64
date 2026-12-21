#include <cstdint>
#include <cstdio>
#include <cstdlib>

static int Run(unsigned count) {
    unsigned char bytes[1024];
    uint32_t seed=0xd0f78903u;
    for (unsigned i=0;i<count;++i) {
        unsigned size=i%1025;
        for (unsigned j=0;j<size;++j) {
            seed=1664525u*seed+1013904223u;
            bytes[j]=static_cast<unsigned char>(seed>>24);
        }
        Test(size ? bytes : nullptr,size,i%5,i&1);
    }
    return 0;
}
