#include "skirmish_vectors.h"
#include "skirmishstorage_fixture.h"
#include "blueprint_catalog.h"
#include "../src/moho/SkirmishBlueprint.h"

namespace abilityvec {
inline U Read(const RAiSkirmishCondition& c) { return U(c.mConditionIntegerOne); }
inline U Read(const RSkirmishFactoryPlatoon& p) { return U(p.mNumToBuild); }
inline U Read(const RAiSkirmishEventBlueprint& e) { return U(e.mMinimum); }
inline U Read(const RArchetypeResearchPlan& p) { return U(p.mNavalResearchPriority); }
inline U Read(const RArchetypeEconomyItem& e) { return U(e.mMassCap); }
inline U Read(const RArchetypeNeuralPlatoonItem& p) { return U(p.mAggressiveness); }
template<class T> U Read(const std::vector<T>& v) {
    U sum=U(v.size());
    for (auto& item:v) sum=sum*37+Read(item);
    return sum;
}
template<class T>
struct Storage {
    std::vector<T> v;
    void Resize(U count) { v.resize(count); }
    void Reserve(U count) { v.reserve(count); }
    void Assign(const Storage& other) { v=other.v; }
    void Set(U i,U code) { Sample(v[i],code,true); }
    void Swap(Storage& other) { v.swap(other.v); }
    void Append(const Storage& seed) { v.push_back(seed.v.front()); }
    void Clear() { v.clear(); }
    void Insert(U i,U count,const Storage& from) { v.insert(v.begin()+i,count,from.v.front()); }
    void Erase(U first,U last) {
        auto it=v.erase(v.begin()+first,v.begin()+last);
        Check(it==v.begin()+first);
    }
    void Verify(const Codes& expected) {
        ++ordinal;
        Check(v.size()==expected.size() && v.size()<=v.capacity());
        Observe(U(v.size()));
        for (U i=0;i<v.size();++i) {
            Sample(v[i],expected[i],false);
            Observe(Read(v[i]));
        }
    }
};
template<class T> void References() {
    catalogtest::Rules rules;
    T data("id",&rules);
    auto* type=gpg::RTYPE_Of<T>();
    auto check=[&](auto* p,bool valid) {
        auto r=gpg::REF_MakeDynamic(p);
        Check(r.mType==type && r.mObj==(valid ? &data:nullptr));
    };
    check(static_cast<T*>(nullptr),false);
    check(&data,true);
    if constexpr (std::is_base_of_v<RAiSkirmishItemBlueprint,T>)
        check(static_cast<RAiSkirmishItemBlueprint*>(&data),true);
}
} // namespace abilityvec

int main(int argc,char** argv) {
    using namespace abilityvec;
    SKIRMISH_RegisterReflection();
    gpg::SER_RunHelpers();
    U n=argc>1 ? U(std::atoi(argv[1])):256;
    References<RAiSkirmishItemBlueprint>();
    References<RAiSkirmishEngineerBlueprint>();
    References<RAiSkirmishFactoryBlueprint>();
    References<RAiSkirmishFormBlueprint>();
    References<RAiSkirmishResponseBlueprint>();
    References<RAiSkirmishBaseBlueprint>();
    References<RAiSkirmishArchetypeBlueprint>();
    RunStorage<Storage<RAiSkirmishCondition>>(n,0);
    RunStorage<Storage<std::vector<RAiSkirmishCondition>>>(n,1);
    RunStorage<Storage<RSkirmishFactoryPlatoon>>(n,2);
    RunStorage<Storage<std::vector<RSkirmishFactoryPlatoon>>>(n,3);
    RunStorage<Storage<RAiSkirmishEventBlueprint>>(n,4);
    RunStorage<Storage<RArchetypeResearchPlan>>(n,5);
    RunStorage<Storage<RArchetypeEconomyItem>>(n,6);
    RunStorage<Storage<RArchetypeNeuralPlatoonItem>>(n,7);
}
