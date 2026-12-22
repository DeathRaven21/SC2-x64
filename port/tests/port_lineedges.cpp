#include "../src/moho/UICommandGraph.h"
#include "../src/moho/GraphLineEdges.h"
#include "lineedges_fixture.h"
#include <algorithm>

namespace lineedges {
using namespace Moho;
static CommandEdge edges[26];
struct Native {
    std::vector<CommandEdge*> v;
    U Size() const { return U(v.size()); }
    CommandEdge* Source(U i,bool alias) const {
        return alias?v[i]:i?edges+i-1:nullptr;
    }
    void Append(U source,bool alias) { AppendLineEdge(v,Source(source,alias)); }
    void Insert(U at,U source,bool alias,bool) {
        auto it=InsertLineEdge(v,at,Source(source,alias));
        Check(it==v.begin()+at);
    }
    static void Trace(CommandEdge* edge) { Show(edge?U(edge-edges+1):0); }
    void Trace() const {
        std::printf(" %u/%u:",Size(),U(v.capacity()));
        for (auto* edge:v) Trace(edge);
    }
    void CopyWords(U n) const {
        std::vector<CommandEdge*> out(n);
        std::copy_n(v.begin(),n,out.begin());
        for (auto* edge:out) Trace(edge);
    }
    static void Limits() {
        try { SimVectorAppendCapacity<4>(0x3fffffffu); std::abort(); }
        catch (const std::length_error& e) { Check(std::string(e.what())=="vector<T> too long"); }
    }
};
} // namespace lineedges
int main(int argc,char** argv) { return lineedges::Run<lineedges::Native>(argc,argv); }