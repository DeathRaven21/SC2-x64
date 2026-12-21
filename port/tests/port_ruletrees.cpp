#include "../src/moho/GameRulesImpl.h"
#include "ruletrees_fixture.h"

namespace ruletrees {
template<class IndexType> struct Map {
    IndexType tree;
    U Size() const { return U(tree.size()); }
    void Insert(const std::string& key,void* token) {
        auto [it,added]=tree.emplace(key,static_cast<typename IndexType::mapped_type>(token));
        std::printf("%d %u ",int(added),Index(it->second));
    }
    void Erase(U first,U last) {
        auto it=tree.erase(std::next(tree.begin(),first),std::next(tree.begin(),last));
        std::printf("%u %u ",Size(),it==tree.end() ? 0 : Index(it->second));
    }
    void Dump() {
        for (auto it=tree.rbegin();it!=tree.rend();++it) Record(it->first,it->second);
        for (const auto& item:tree) std::printf("%u ",Index(item.second));
    }
};
template<class IndexType> void Run(unsigned i) {
    Map<IndexType> map;
    Trial(map,i%21,i/21);
}
} // namespace ruletrees

int main(int argc,char** argv) {
    using Rules=Moho::RRuleGameRulesImpl;
    unsigned n=argc>1 ? std::atoi(argv[1]) : 336;
    for (unsigned i=0;i<n;++i) switch (i%21) {
        case 0: ruletrees::Run<decltype(Rules::mUnits)>(i); break;
        case 1: ruletrees::Run<decltype(Rules::mProjectiles)>(i); break;
        case 2: ruletrees::Run<decltype(Rules::mProps)>(i); break;
        case 3: ruletrees::Run<decltype(Rules::mMeshes)>(i); break;
        case 4: ruletrees::Run<decltype(Rules::mAbilities)>(i); break;
        case 5: ruletrees::Run<decltype(Rules::mWeapons)>(i); break;
        case 6: ruletrees::Run<decltype(Rules::mAnimTrees)>(i); break;
        case 7: ruletrees::Run<decltype(Rules::mRawAnims)>(i); break;
        case 8: ruletrees::Run<decltype(Rules::mAnimPacks)>(i); break;
        case 9: ruletrees::Run<decltype(Rules::mCostumes)>(i); break;
        case 10: ruletrees::Run<decltype(Rules::mCostumeSets)>(i); break;
        case 11: ruletrees::Run<decltype(Rules::mVendors)>(i); break;
        case 12: ruletrees::Run<decltype(Rules::mVendorCostumeItems)>(i); break;
        case 13: ruletrees::Run<decltype(Rules::mVendorWeaponItems)>(i); break;
        case 14: ruletrees::Run<decltype(Rules::mSkirmishEngineers)>(i); break;
        case 15: ruletrees::Run<decltype(Rules::mSkirmishFactories)>(i); break;
        case 16: ruletrees::Run<decltype(Rules::mSkirmishForms)>(i); break;
        case 17: ruletrees::Run<decltype(Rules::mPlatoons)>(i); break;
        case 18: ruletrees::Run<decltype(Rules::mSkirmishResponses)>(i); break;
        case 19: ruletrees::Run<decltype(Rules::mSkirmishBases)>(i); break;
        case 20: ruletrees::Run<decltype(Rules::mSkirmishArchetypes)>(i); break;
    }
}
