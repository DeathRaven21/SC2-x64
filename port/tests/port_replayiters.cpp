#include "replayiters_fixture.h"
#include "../src/moho/SpecialFileIndex.h"

namespace replayiters {
struct Native {
    void Test(U size,U left,U right,U word) {
        Moho::SpecialFileNames names(size);
        auto end=names.end(),begin=names.begin();
        std::printf(" %u",U(end-begin));
        using It=Moho::SpecialFileNames::iterator;
        It a{},b{},copy{};
        a=begin+left+1;
        b=begin+right+1;
        auto last=std::prev(a);
        --a;
        --b;
        copy=a;
        Check(last==a);
        std::printf(" %u %u",U(last-begin),U(b-begin));
        std::printf(" %u %u %u",U(copy!=b),U(copy==b),U(b==copy));
        std::pair<U,U> pair{~word,0};
        pair.second=word;
        Check(pair.first==~word);
        std::printf(" %08x",pair.second);
    }
};
} // namespace replayiters
int main(int argc,char** argv) { return replayiters::Run<replayiters::Native>(argc,argv); }
