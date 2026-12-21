#include "../src/moho/GameRulesImpl.h"
#include "rulehash_fixture.h"

namespace rulehash {
using namespace Moho;
template<class T> struct Map {
    RuleEffectIndex<T> table;
    void Insert(U key,void* token) {
        auto [it,added]=table.emplace(key,static_cast<T*>(token));
        Require(it==table.find(key));
        std::printf("%u:%u ",Index(it->second),U(added));
    }
    void Print() {
        std::printf("/%u:%u ",table.BucketCount(),U(table.size()));
        for (auto& item:table)
            std::printf("%u:%u ",Index(item.second),table.Bucket(item.first));
    }
};
template<class T> void Compare(U i) { Map<T> map; Trial(map,i); }

template<class T> struct Owned final : T {
    U id;
    explicit Owned(U value) : id(value) {}
    ~Owned() override { std::printf("%u ",id); }
};
struct Catalog {
    RRuleGameRulesImpl rules;
    template<class T> void AddTo(RuleEffectIndex<T>& table,U key,U id) {
        auto [it,ok]=table.Adopt(key,std::make_unique<Owned<T>>(id));
        Require(ok && it->owned.get()==it->second && it==table.find(key));
    }
    void Add(U kind,U key,U id) {
        if (!kind) AddTo(rules.mEmitters,key,id);
        else if (kind==1) AddTo(rules.mBeams,key,id);
        else AddTo(rules.mTrails,key,id);
    }
};
}
int main(int argc,char** argv) {
    using namespace Moho;
    unsigned n=argc>1 ? std::atoi(argv[1]) : 96;
    for (unsigned i=0;i<n;++i) {
        if (!(i%3)) rulehash::Compare<REmitterBlueprint>(i);
        else if (i%3==1) rulehash::Compare<RBeamBlueprint>(i);
        else rulehash::Compare<RTrailBlueprint>(i);
        rulehash::Teardown<rulehash::Catalog>(i);
        std::putchar('\n');
    }
}
