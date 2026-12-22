#include "WldTerrainState.h"
#include "worldowner_fixture.h"
#include <cstring>

namespace worldowner {
using namespace Moho;
struct Native {
    std::unique_ptr<CWldTerrainRes> world=CWldTerrainRes::Create();
    static void Lifecycle() {
        STIMap borrowed(8,4);
        std::weak_ptr<const HeightMap> heights;
        {
            CWldTerrainRes view(borrowed);
            Check(&view.Map()==&borrowed);
            view.SetMap(std::make_unique<STIMap>(8,4));
            heights=view.Map().SharedHeights();
            Check(!heights.expired());
            view.SetMap(std::make_unique<STIMap>(4,4));
            Check(heights.expired());
            heights=view.Map().SharedHeights();
        }
        Check(heights.expired() && borrowed.Width()==8 && borrowed.Height()==4);
        CWldTerrainRes::PendingAreas areas;
        for (int i=0;i<4;++i) areas.push_back({i,i+2,3,5});
        auto it=areas.erase(areas.begin());
        Check(it==areas.begin() && it->x0==1);
        areas.clear();
        Check(areas.empty());
    }
    void Initial() {
        Check(!world->HasMap() && !world->Mesh() && !world->Decals());
        const auto& view=*world;
        Check(&world->Sky()==&view.Sky() && world->PendingHeights().empty());
        std::printf("%s ",world->Sky().TexturePath().c_str());
        Print(world->SunDirection()); Print(world->SunColor()); Print(world->ShadowColor());
    }
    void Map(int width,int height) {
        world->SetMap(std::make_unique<STIMap>(width,height));
        Check(world->HasMap());
        Print(world->PlayableArea());
    }
    void Add(Rect r) { world->QueueHeightChange(r); }
    void Trace() {
        Print(U(world->PendingHeights().size()));
        for (auto& r:world->PendingHeights()) Print(r);
    }
    static void Limit() {
        detail::CheckTerrainChangeCount(0x0ffffffe);
        try { detail::CheckTerrainChangeCount(0x0fffffff); Check(false); }
        catch (const std::length_error& ex) { Check(!std::strcmp(ex.what(),"list<T> too long")); }
    }
};
} // namespace worldowner
int main(int argc,char** argv) { return worldowner::Run<worldowner::Native>(argc,argv); }
