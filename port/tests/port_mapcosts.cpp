#include "../src/moho/SimulationMap.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Disk.h"
#include "../src/moho/Sim.h"
#include "gpg/Bdf.h"
using BaseIO=gpg::BdfIO;
#include "mapcosts_fixture.h"

namespace mapcosts {
using namespace Moho;
struct Files final : CVirtualFileSystem {
    void Reset(const DiskMappings&,const char*) override { std::abort(); }
    void AddSearchPath(const char*,const std::string&,bool,const char*) override { std::abort(); }
    std::string Resolve(const char* name,DiskFileInfo* info) override { Require(!info);return Virtual(name); }
    std::string ToVirtual(const char*) override { std::abort(); }
    bool GetInfo(const char*,DiskFileInfo*) override { std::abort(); }
    std::vector<std::string> List(const char*,const char*,bool) override { std::abort(); }
    std::vector<std::string> ListDirectories(const char*) override { std::abort(); }
};
struct Native {
    Sim sim;
    Reader input;
    Native() {
        DISK_SetFileSystem(std::make_unique<Files>());
        Case d;
        for (U i=1;i<=4;++i) {
            d.Generate(1,i);
            STIMap map(d.w,d.h);
            sim.mMap=&map;
            SimulationMap owner(sim);
            Require(!owner.LoadCosts(source,&input));
            Require(sim.mPathGrids->costs.empty() && sim.mPathGrids->regions.empty());
        }
        sim.mMap=nullptr;
    }
    void Sample(const Case& d) {
        HeightMap heights(d.w,d.h);
        std::copy(d.heights.begin(),d.heights.end(),heights.Data());
        STIMap map(heights);
        map.SetWater(d.hasWater,d.elevation);
        sim.mMap=&map;
        {
            SimulationMap owner(sim);
            auto& o=*sim.mOccupancy;
            Require(o.dirty && o.db && o.contacts && o.platforms && sim.mGroupPlanner);
            for (const auto* p:{&o.ground,&o.water,o.reserved})
                d.CheckBits(p->mBits,p->mWords,p->mWidth,p->mHeight,p->mStride);
            bool loaded=owner.LoadCosts(source,&input);
            auto& g=*sim.mPathGrids;
            Require(g.costs.size()==g.regions.size() && loaded==!g.costs.empty() &&
                    loaded==bool(g.obstacles));
            std::printf("%u %u",unsigned(sim.mWaterChecks),unsigned(g.costs.size()));
            for (unsigned i=0;i<g.costs.size();++i)
                for (auto* layer:{g.costs[i],g.regions[i]})
                    d.Layer(layer->data,layer->width,layer->height);
            std::puts("");
        }
        Require(!sim.mOccupancy && !sim.mPathGrids && !sim.mGroupPlanner);
        sim.mMap=nullptr;
    }
};
} // namespace mapcosts
int main(int argc,char** argv) { return mapcosts::Run<mapcosts::Native>(argc,argv); }
