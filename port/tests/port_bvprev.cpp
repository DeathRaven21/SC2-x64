#include "../src/moho/BVIntSet.h"
#include <algorithm>
static unsigned Prev(unsigned start,const unsigned* words,unsigned n,unsigned pos) {
    Moho::BVIntSet set;
    set.mFirstWord=start;
    set.mWords.resize(n,0u);
    std::copy_n(words,n,set.mWords.begin());
    return set.GetPrev(pos);
}
#include "bvprev.inc"
int main(int argc,char** argv) { return Probe(argc>1 ? std::atoi(argv[1]) : 5000); }
