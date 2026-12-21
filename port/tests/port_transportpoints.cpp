#include "transportpoints_fixture.h"
#include "../src/moho/Unit.h"
#include "../src/moho/AiTransportImpl.h"
#include <algorithm>

namespace transportpoints {
using Bone=Moho::CAiTransportImpl::Bone;
using Points=Moho::CAiTransportImpl::Bones;
static Bone At(const Item& p) { return Bone{p.index,{p.x,p.y,p.z},p.value}; }
static void Dump(const Points& v) {
    static_assert(sizeof(Bone)==sizeof(Item));
    Print(U(v.size()));
    for (const auto& p:v) Print(p);
}
struct Native {
    static void Setup() {}
    static void Exercise(const Sample& d) {
        Points a;
        a.reserve(d.capacity);
        for (U i=0;i<d.size;++i) a.push_back(At(d.points[i]));
        auto it=a.insert(a.begin()+d.index,At(d.points[12]));
        Check(it==a.begin()+d.index);
        Dump(a);
        Points b=a;
        Dump(b);
        a.insert(a.begin()+d.index,d.extra,At(d.points[13]));
        Dump(a);
        a.reserve(32);
        Dump(a);
        a.swap(b);
        std::transform(d.points.begin(),d.points.begin()+a.size(),a.begin(),At);
        Dump(a);
        std::fill(b.begin(),b.end(),At(d.points[15]));
        Dump(b);
        a.clear();
        a.clear();
        Check(a.empty());
        std::vector<int> numbers(d.size);
        auto cap=numbers.capacity();
        numbers.clear();
        Check(numbers.empty() && numbers.capacity()==cap);
    }
};
} // namespace transportpoints
int main(int argc,char** argv) { return transportpoints::Run<transportpoints::Native>(argc,argv); }