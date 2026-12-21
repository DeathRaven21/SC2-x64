#include "spatialhits_fixture.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Entity.h"
#include <memory>

namespace spatialhits {
using namespace Moho;
static gpg::Vector3 V(Point p) { return {p.x,p.y,p.z}; }
struct Native {
    SpatialDB db{64,64};
    STIMap terrain{64,64};
    gpg::BitArray2D mask{64,64};
    BuildOccupancy space{terrain,mask,mask,&db};
    Entity items[count];
    std::unique_ptr<SpatialEntry> entries[count];
    gpg::fastvector_n<Entity*,20> candidates;
    gpg::fastvector_n<SpatialHit,4> hits;
    Native() {
        for (U i=0;i<count;++i) entries[i]=std::make_unique<SpatialEntry>(db,Layer(i),items+i);
    }
    U Index(const Entity* p) const { return U(p-items); }
    void Update(U i,Point point,Box box) {
        items[i].mVariable.mTransform28.position=V(point);
        entries[i]->Update({V(box.low),V(box.high)});
    }
    void Show() const {
        std::printf("H%u",U(hits.capacity()));
        for (const auto& hit:hits)
            std::printf(" %u,%u,%x",hit.type,Index(hit.entity),floats::Bits(hit.value));
        std::puts("");
    }
    void Query(Point center,Point other,float radius,U flags) {
        space.QueryLine(V(center),V(other),flags,candidates);
        std::printf("L%u ",U(candidates.capacity()));
        for (auto* p:candidates) std::printf("%u,",Index(p));
        space.QueryRadius(V(center),radius,flags,hits);
        Show();
    }
    void Insert() {
        SpatialHit extra[8]{};
        for (U i=0;i<8;++i) extra[i]={i+10,items+i,float(i)+.5f};
        hits.ResetStorage();
        auto put=[&](U at,U first,U last) {
            hits.InsertRange(hits.begin()+at,extra+first,extra+last);
            Show();
        };
        put(0,0,2);
        put(0,2,3);
        put(1,3,8);
        put(6,3,5);
        put(9,0,3);
        put(0,3,5);
    }
};
} // namespace spatialhits

int main(int argc,char** argv) {
    return spatialhits::Run<spatialhits::Native>(argc,argv);
}
