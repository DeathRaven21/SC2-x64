#include "classic_locale.h"
static int* errors;
static int& Error() { return *errors; }
static double Parse(const char* text,char** end) {
    if (end) return CallF(0xf0dac6,{},{P(text),P(end)});
    return CallF(0xeff46c,{},{P(text)});
}
#include "../decimal_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    errors=reinterpret_cast<int*>(Call(0xf0046b));
    return Run(argc>1?std::atoi(argv[1]):20000);
}
