#include "classic_locale.h"
#include "../float_fixture.h"
static void Print(float v) {
    std::printf("%08x",floats::Bits(v));
    double promoted=v;
    uint32_t words[2];
    std::memcpy(words,&promoted,sizeof words);
    // The original reflected-float getter only reserves 30 bytes. Call
    // the very same formatter directly with room for all binary32 values.
    for (const char* format:{"%.6g","%0.14g","%f"}) {
        char out[128]{};
        auto len=Call(0xefecbe,{},{P(out),P(format),words[0],words[1]});
        if (len!=std::strlen(out)) std::abort();
        std::printf(" %s",out);
    }
    std::putchar('\n');
}
#include "../floattext_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    return Run(argc>1 ? unsigned(std::atoi(argv[1])) : 65536);
}
