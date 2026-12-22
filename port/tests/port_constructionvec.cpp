#include "../src/moho/AiConstructionUtility.h"
#include "constructionvec_fixture.h"
#include <algorithm>

namespace constructionvec {
using Vector=decltype(Moho::AiConstructionUtility::mBuildingTypeToId);
static void Trace(const Vector& values) {
    std::printf("[");
    for (auto& m:values) Digest(m);
    std::printf("]");
}
struct Native {
    static void Exercise(Trial d) {
        U n=d.Count();
        Vector src,assigned;
        src.reserve(n);
        assigned.reserve(d.Reserve());
        for (U j=0;j<n;++j) src.push_back(d.Entry(j));
        for (U j=0;j<d.Existing();++j) assigned.push_back(d.Entry(j+41));
        Vector copy(src);
        assigned=src;
        auto& same=assigned;
        assigned=same;
        Trace(assigned);
        if (n) {
            auto single=src[d.Selected()];
            Digest(single);
            std::fill(copy.begin(),copy.end(),single);
            Trace(copy);
            std::copy(src.begin(),src.end(),copy.begin());
            copy.front().swap(copy.back());
            std::rotate(copy.begin(),copy.end()-1,copy.end());
            Trace(copy);
            Vector range(copy.begin(),copy.end());
            Trace(range);
            Vector filled(n,src[d.Selected()]);
            Trace(filled);
            auto mid=filled.begin()+d.i%(n+1);
            filled.erase(filled.begin(),mid);
            filled.clear();
        }
        Vector moved(n);
        for (U j=0;j<n;++j) moved[j].swap(assigned[j]);
        Trace(moved);
        Trace(assigned);
        copy.clear();
        Check(copy.empty());
        Trace(src);
    }
};
} // namespace constructionvec

int main(int argc,char** argv) {
    return constructionvec::Run<constructionvec::Native>(argc,argv);
}
