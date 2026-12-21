#include "../src/gpg/FloatText.h"
#include "float_fixture.h"
#include <initializer_list>
static void Print(float v) {
    using namespace gpg;
    std::printf("%08x",floats::Bits(v));
    for (auto format:{FloatFormat::General6,FloatFormat::General14,FloatFormat::Fixed6})
        std::printf(" %s",FloatText(v,format).data);
    std::putchar('\n');
}
#include "floattext_script.inc"
int main(int argc,char** argv) {
    return Run(argc>1 ? unsigned(std::atoi(argv[1])) : 65536);
}
