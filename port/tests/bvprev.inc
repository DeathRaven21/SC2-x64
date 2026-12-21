#include "float_fixture.h"

static int Probe(unsigned count) {
    floats::Random random{0xb337f004};
    for (unsigned i=0;i<count;++i) {
        unsigned n=2+random.Next()%19;
        unsigned words[20]{};
        unsigned start=i%4==0 ? 0 : i%4==1 ? 0x8000000u-n : random.Next()%(0x8000000u-n);
        // The original reads backwards without a bound. Keep at least one
        // earlier nonzero word and query only the final stored word.
        words[0]=1u<<(random.Next()&31);
        if (i&64) for(unsigned j=1;j+1<n;++j) words[j]=random.Next();
        switch ((i>>7)%4) {
          case 0: words[n-1]=1u<<((i>>2)&31); break;
          case 1: words[n-1]=~0u; break;
          case 2: words[n-1]=random.Next(); break;
        }
        unsigned pos=((start+n-1)<<5)+(i&31)+1;
        std::printf("%u\n",Prev(start,words,n,pos));
    }
    return 0;
}
