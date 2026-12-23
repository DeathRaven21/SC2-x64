#include "wordops_fixture.h"
#include <algorithm>
#include <cstring>

namespace wordops {
// These compiler bodies have no confirmed callers. Compare only their
// observable data effects, without assigning a game-specific purpose.
struct Native {
    static U LowByte(U input) { return (input&~255u)|1u; }
    static void Empty(U*) {}
    static void Store(U* output,U value,U) { *output=value; }
    static void Pair(U* output,U first,U bit,bool) {
        *output=first;
        output[1]=(output[1]&~255u)|bit;
    }
    static void Erase(U* words,U& size,U first,U last,bool clear,bool) {
        if (first!=last) {
            std::memmove(words+first,words+last,(size-last)*sizeof(U));
            size-=last-first;
        }
        if (clear) size=0;
    }
    static void Copy(U* dest,const U* src,U count,U) {
        std::memmove(dest,src,count*sizeof(U));
    }
    static void Fill(U* dest,U count,U value,U) {
        std::fill_n(dest,count,value);
    }
    static void Assign(U* output,U value) { *output=value; }
};
} // namespace wordops

int main(int argc,char** argv) { return wordops::Run<wordops::Native>(argc,argv); }
