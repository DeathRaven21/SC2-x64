#include "float_fixture.h"
extern "C" {
#include <lua.h>
#include <lstring.h>
#include <ltable.h>
}
namespace hashfixture {
static unsigned StringHash(const char* text,unsigned n) {
    return luaS_korehash(text,n);
}
static unsigned NumberHash(unsigned bits,unsigned size) {
    return luaH_korenumber(floats::FromBits(bits),size);
}
}
#include "korehash_script.inc"
int main(int argc,char** argv) {
    return hashfixture::Run(argc>1?unsigned(std::atoi(argv[1])):65536);
}
