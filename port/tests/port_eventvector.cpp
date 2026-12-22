#include "../src/moho/AiEventVector.h"
#include "../src/moho/AiSkirmishEvent.h"
#include "../src/moho/Platoon.h"
#include "../src/moho/AiSkirmishItem.h"
#include "eventvector_fixture.h"
#include <type_traits>

namespace eventvector {
using namespace Moho;
template<Link L> struct Native {
    using T=std::conditional_t<L==Link::Item,AiSkirmishItem,
        std::conditional_t<L==Link::Platoon,CPlatoon,
        std::conditional_t<L==Link::Response,AiSkirmishResponse,AiSkirmishEvent>>>;
    inline static T targets[7]{};
    std::vector<T*> v;
    Native(U n,U seed) {
        Reserve(n);
        for (U i=0;i<n;++i) {
            U j=(seed+3*i)%8;
            AppendEventLink(v,j?targets+j-1:nullptr);
        }
    }
    void Reserve(U n) { ReserveEventLinks(v,n); }
    void Insert(U index,U count,U source) { InsertEventLinks(v,index,count,v[source]); }
    void Assign(const Native& other) { v=other.v; }
    void Swap(Native& other,U) { v.swap(other.v); }
    void Trace() const {
        Show(U(v.size()));Show(U(v.capacity()));
        for (auto* p:v) Show(p?U(p-targets)+1:0);
    }
    static void Limits() {
        Native d(1,2);
        for (bool grow:{false,true}) {
            try {
                if (grow) d.Insert(0,0x3fffffffu,0);
                else d.Reserve(0x40000000u);
                std::abort();
            } catch (const std::length_error& e) {
                Check(std::string(e.what())=="vector<T> too long" && d.v.size()==1);
            }
        }
    }
};
} // namespace eventvector

int main(int argc,char** argv) { return eventvector::Cases<eventvector::Native>(argc,argv); }
