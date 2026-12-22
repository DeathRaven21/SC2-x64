#include "../src/moho/GraphBuckets.h"
#include "graphbuckets_fixture.h"
#include <list>
#include <string>

namespace graphbuckets {
struct Native {
    using It=std::list<U>::iterator;
    std::list<U> nodes;
    It keys[26];
    Moho::GraphBuckets<It> v;
    explicit Native(U) {
        for (U i=0;i<26;++i) keys[i]=nodes.insert(nodes.end(),i);
    }
    U Size() const { return U(v.size()); }
    U Capacity() const { return U(v.capacity()); }
    void Set(U i,U key) { v[i]=keys[key]; }
    void Assign(U n,U source,bool alias) { v.assign(n,alias?v[source]:keys[source]); }
    void Insert(U at,U n,U source,bool alias) { v.Insert(at,n,alias?v[source]:keys[source]); }
    void Trace() const { for (auto it:v) Show(*it); }
    static void Limits() {
        Native test(0);
        test.Assign(1,0,false);
        for (auto count : {0x3fffffffu,0x40000000u,0xffffffffu}) {
            try { test.Insert(0,count,0,true); std::abort(); }
            catch (const std::length_error& e) {
                Check(test.Size()==1 && std::string(e.what())=="vector<T> too long");
            }
        }
    }
};
} // namespace graphbuckets
int main(int argc,char** argv) {
    return graphbuckets::Run<graphbuckets::Native>(argc,argv);
}