#include "syncvector_fixture.h"
#include "../src/moho/SimSyncVector.h"
#include <string>

namespace syncvector {
using namespace Moho;
struct Native {
    std::vector<SimSyncDiscrepancy> v;
    Native(U n,U cap,U seed) {
        v.reserve(cap);
        for (U i=0;i<n;++i) AppendSyncDiscrepancy(v,Make<SimSyncDiscrepancy>(seed+11*i));
    }
    void Insert(U i,U source) {
        auto extra=Make<SimSyncDiscrepancy>(0xface3210u);
        auto it=InsertSyncDiscrepancy(v,i,source==~0u ? extra:v[source]);
        Check(it==v.begin()+i);
    }
    void Append(U source) { AppendSyncDiscrepancy(v,v[source]); }
    void Assign(const Native& other) { v=other.v; }
    void Trace() const {
        Show(U(v.size()));Show(U(v.capacity()));
        for (auto& r:v) ShowRecord(r);
    }
    static void Limits() {
        Check(SimVectorCount<40>(0x6666666)==0x6666666);
        try { (void)SimVectorCount<40>(0x6666667); }
        catch (const std::length_error& e) {
            Check(std::string(e.what())=="vector<T> too long");
            return;
        }
        std::abort();
    }
};
} // namespace syncvector

int main(int argc,char** argv) {
    return syncvector::Cases<syncvector::Native>(argc,argv);
}
