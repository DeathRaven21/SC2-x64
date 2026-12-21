#include "weaponlayers_fixture.h"
#include "../src/moho/WeaponBlueprint.h"

namespace weaponlayers {
using namespace Moho;
struct Native {
    RWeaponBlueprintFireCaps fire;
    RWeaponBlueprintDisallow restrict{nullptr};
    explicit Native(int) {}
    void Set(U key,U info) {
        fire.mLayers[ELayer(key)]=ELayer(info);
        auto& c=restrict.mLayers[ELayer(key)];
        c.mSet.Add(info);
        c.mSet.Add(info+176);
    }
    void Remove(U first,U end) {
        auto& f=fire.mLayers;
        auto& r=restrict.mLayers;
        f.erase(f.lower_bound(ELayer(first)),f.lower_bound(ELayer(end)));
        r.erase(r.lower_bound(ELayer(first)),r.lower_bound(ELayer(end)));
    }
    void Clear() {
        fire.mLayers.clear();
        restrict.mLayers.clear();
    }
    void Trace(U key) {
        auto& f=fire.mLayers;
        auto& r=restrict.mLayers;
        Check(f.size()==r.size());
        std::printf("%u",unsigned(f.size()));
        for (auto& pair:f) std::printf(" %d:%d",int(pair.first),int(pair.second));
        for (auto it=r.rbegin();it!=r.rend();++it) {
            auto& set=it->second.mSet;
            std::printf(" %d:%u",int(it->first),set.mFirstWord);
            for (auto word:set.mWords) std::printf(",%x",word);
        }
        std::printf(" %d",int(fire.Get(ELayer(key))));
        auto copy=restrict.Get(ELayer(key));
        std::printf(" %u",copy.mSet.mFirstWord);
        for (auto word:copy.mSet.mWords) std::printf(",%x",word);
        // Get returns an independent copy, even when the words are on the heap.
        copy.mSet.Add(511);
    }
};
} // namespace weaponlayers

int main(int argc,char** argv) {
    return weaponlayers::Run<weaponlayers::Native>(argc>1 ? std::atoi(argv[1]) : 4096);
}
