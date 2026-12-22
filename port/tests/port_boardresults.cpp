#include "LeaderboardResults.h"
#include "boardresults_fixture.h"

namespace boardresults {
struct Native {
    Moho::LeaderboardResults data;
    void Fill(U seed,U count) {
        data.Reserve(count);
        for (U i=0;i<count;++i) data.items.emplace_back().text=Name(seed+i);
    }
    void Shrink(U first) { data.items.resize(first); }
    void Release() {
        data.Release();
        Check(!data.items.capacity());
    }
    U Count() const { return U(data.items.size()); }
    const char* At(U i) const { return data.items[i].text.c_str(); }
    static void Limits() {
        Check(Moho::LeaderboardResults::Count(0x4924924)==0x4924924);
        try {
            Moho::LeaderboardResults results;
            results.Reserve(0x4924925);
            std::abort();
        } catch (const std::length_error& e) { Check(std::string(e.what())=="vector<T> too long"); }
    }
};
} // namespace boardresults
int main(int argc,char** argv) { return boardresults::Run<boardresults::Native>(argc,argv); }