#include "orig32.h"
namespace hashfixture {
static unsigned StringHash(const char* text,unsigned n) {
    return Call(0xed5ef0,{},{P(text),n});
}
static unsigned NumberHash(unsigned bits,unsigned size) {
    return Call(0xed30e0,{},{size,bits});
}
}
#include "../korehash_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return hashfixture::Run(argc>1?unsigned(std::atoi(argv[1])):65536);
}
