#include "gameapplicationstats_native.h"

namespace appstats {
struct Native {
    EngineStats stats;
    GameApplicationStats data{stats};
    static std::string Size(int value) { return GameApplicationStats::Size(value); }
    void Update(const std::vector<Region>& input) { data.AddressSpace(NativeRegions(input)); }
    void Dump(U index) { appstats::Dump(stats,index); }
    ~Native() {
        stats.Remove("Heap");
        data.AddressSpace(NativeRegions(Regions(0)));
        auto* n=stats.GetItem(names[3],false);
        Check(n && n->mType==STAT_TYPE_INT && n->mValue==1 && n->mMode==STAT_PULSE_NONE);
    }
};
} // namespace appstats
int main(int argc,char** argv) { return appstats::Run<appstats::Native>(argc,argv); }
