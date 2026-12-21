#include "float_fixture.h"
#include <cstdio>
#include <cstdlib>

static int Run(unsigned count,const char* path) {
    Setup();
    FILE* file=std::fopen(path,"w+b");
    if (!file) return 2;
    floats::Random rng{0x49bee0};
    for (unsigned n=0;n<count;++n) {
        gpg::Sphere source{{floats::FromBits(rng.Next()),floats::FromBits(rng.Next()),
                            floats::FromBits(rng.Next())},floats::FromBits(rng.Next())};
        if (!(n%6)) source.center.y=floats::FromBits(0xff801234u);
        if (!(n%11)) source.radius=floats::FromBits(0x7f801234u);
        if (!(n%17)) source.center.x=-0.f;
        gpg::Sphere destination{{},-100.f};
        const bool sphere=(n&1)!=0,direct=(n&2)!=0;
        std::rewind(file);
        Save(file,source,sphere,direct);
        long length=std::ftell(file);
        if (length<=0 || length>128) return 3;
        std::rewind(file);
        for (long i=0;i<length;++i) std::printf("%02x",std::fgetc(file));
        std::putchar(' ');
        std::rewind(file);
        Load(file,destination,sphere,direct);
        if (std::ftell(file)!=length) return 4;
        floats::Print(destination);
        std::putchar('\n');
    }
    std::fclose(file);
    std::remove(path);
    return 0;
}
