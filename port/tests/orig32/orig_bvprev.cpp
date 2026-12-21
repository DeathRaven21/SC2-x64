#include "orig32.h"
static unsigned Prev(unsigned start,const unsigned* words,unsigned n,unsigned pos) {
    unsigned set[]{start,0,P(words),P(words+n),P(words+n),P(words)};
    return Call(0x401500,{pos,0,P(set)});
}
#include "../bvprev.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return Probe(argc>1 ? std::atoi(argv[1]) : 5000);
}
