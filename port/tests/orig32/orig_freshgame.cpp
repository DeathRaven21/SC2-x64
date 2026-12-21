#include "fresh_empty.h"

namespace freshgame {
static void Compare(U s,const Request& d) {
    Show((Word(s+0x93c)-Word(s+0x938))/4);
    Show(Word(s+0xb18));Show(Word(Word(s+0x924)));
    for (U i=0;i<d.count;++i) {
        U a=Word(Word(s+0x938)+4*i);
        Name(platoon32::Text(a+12));Name(platoon32::Text(a+40));
        for (U off=0xa0;off<0xdc;off+=4) Show(Word(a+off));
    }
    Trace();
    for (U i=0;i<d.count+1;++i) {
        *reinterpret_cast<unsigned char*>(s+0x91c)=0;
        Call(0x87d830,{0,s},{1});
        Require(Word(s+0x91c)&255);
        Show(Word(s+0x920));Show(Word(s+0x905)&255);Show(Word(Word(s+0x924)));
        for (U j=0;j<d.count;++j) {
            U army=Word(Word(s+0x938)+4*j);
            for (U off=0xa0;off<0xdc;off+=4) Show(Word(army+off));
        }
        U digest[4]{};
        Call(0xb7fcd0,{0,0,0,0,s+0x58,P(digest)});
        for (auto v:digest) Show(v);
        ++Word(s+0x918);
    }
}
} // namespace freshgame
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace freshgame;
    Setup();
    unsigned n=argc>1 ? unsigned(std::atoi(argv[1])):128;
    for (unsigned i=0;i<n;++i) {
        EmptyGame(Request(i),false,Compare);
        Require(!taskcounts32::Count(0x4f5660) && watch32::Empty());
    }
    Finish();
}
