#include "rangeregistry_fixture.h"
#include "../src/moho/RangeRegistry.h"

namespace rangereg {
using namespace Moho;
struct Native {
    RangeRegistry::Entries values;
    static U Type(const RangeExtractor* object) {
        if (!object) return 0;
        if (dynamic_cast<const CombinedMilitaryExtractor*>(object)) return 1;
        if (auto* weapon=dynamic_cast<const WeaponExtractor*>(object)) return 100+weapon->category;
        if (dynamic_cast<const CountermeasureExtractor*>(object)) return 3;
        if (dynamic_cast<const ShieldExtractor*>(object)) return 4;
        if (dynamic_cast<const IntelExtractor*>(object)) return 5;
        if (dynamic_cast<const OmniExtractor*>(object)) return 6;
        if (dynamic_cast<const RadarExtractor*>(object)) return 7;
        if (dynamic_cast<const SonarExtractor*>(object)) return 8;
        if (dynamic_cast<const CounterIntelExtractor*>(object)) return 9;
        if (dynamic_cast<const MiscellaneousExtractor*>(object)) return 10;
        if (dynamic_cast<const WaypointAbilityExtractor*>(object)) return 11;
        std::abort();
    }
    static void Inspect(int i) {
        RangeRegistry local;
        const auto& registry=i&1?RangeRegistry::Get():local;
        Check(registry.All().size()==15);
        for (const auto& [name,entry]:registry.All()) {
            auto* object=registry.Find(name);
            Check(object && object==entry.get());
            Record(name,Type(object));
        }
        for (const char* name:{"","allmilitary","Maximum","DIRECTFIRE","Omni","Shield",
                               "An unknown extractor"}) Record(name,Type(registry.Find(name)));
    }
    U Size() const { return unsigned(values.size()); }
    void Insert(const std::string& name,bool direct) {
        U before=Size();
        if (direct) {
            auto [at,added]=values.try_emplace(name);
            Check(at->first==name && added==(Size()!=before));
        } else Check(!RangeRegistry::Slot(values,name));
        std::printf("%u ",Size()-before);
    }
    void Erase(U first,U last) {
        auto at=std::next(values.begin(),first);
        auto end=std::next(values.begin(),last);
        Check(values.erase(at,end)==end);
    }
    void Dump() const {
        for (const auto& entry:values) Record(entry.first,0);
        auto n=Size();
        for (auto it=values.rbegin();it!=values.rend();++it)
            Check(it->first==std::next(values.begin(),--n)->first);
    }
    static void Limits() {
        RangeRegistry::CheckSize(0x7fffffd);
        try { RangeRegistry::CheckSize(0x7fffffe);std::abort(); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"map/set<T> too long")); }
    }
};
} // namespace rangereg

int main(int argc,char** argv) { return rangereg::Run<rangereg::Native>(argc,argv); }
