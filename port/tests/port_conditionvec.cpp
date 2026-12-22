#include "../src/moho/AiConditionVector.h"
#include "conditionvec_fixture.h"
#include <string>

namespace conditionvec {
using namespace Moho;
struct Native {
    AiConditionGroups v;
    Native(U n,U seed) {
        Reserve(n);
        for (U i=0;i<n;++i) {
            U s=seed+i,count=s%8;
            auto& row=v.emplace_back();
            row.reserve(count+2);
            for (U j=0;j<count;++j) row.push_back(Value(s,j));
        }
    }
    void Reserve(U n) { ReserveConditionGroups(v,n); }
    void Insert(U at,U count,U src) { InsertConditionGroups(v,at,count,v[src]); }
    void Erase(U first,U last) { EraseConditionGroups(v,first,last); }
    void Assign(const Native& other) { v=other.v; }
    void Swap(Native& other,U) { v.swap(other.v); }
    static void Row(const AiConditionIds& row) {
        Show(U(row.size()));Show(U(row.capacity()));
        for (auto id:row) Show(id);
    }
    void Placement(U index) {
        for (U i=0;i<2;++i) {
            AiConditionIds copy(v[index]);
            Check(copy.empty() || copy.data()!=v[index].data());
            Row(copy);
        }
    }
    void Trace() const {
        Show(U(v.size()));Show(U(v.capacity()));
        for (auto& row:v) Row(row);
    }
    static void Limits() {
        Native d(1,0);
        for (bool grow:{false,true}) {
            try {
                if (grow) d.Insert(0,0x0fffffffu,0);
                else d.Reserve(0x10000000u);
                std::abort();
            } catch (const std::length_error& e) {
                Check(std::string(e.what())=="vector<T> too long" && d.v.size()==1);
            }
        }
    }
};
} // namespace conditionvec

int main(int argc,char** argv) { return conditionvec::Cases<conditionvec::Native>(argc,argv); }
