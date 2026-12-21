#include "spatial_entities.h"
#include "unit_runtime.h"
#include "../spatialhits_fixture.h"

namespace spatialhits {
using namespace spatial32;
struct Original {
    Space space{64,64};
    unit32::Entity items[count];
    List<U,20> candidates;
    List<Hit,4> hits;
    Original() {
        Call(0x83ed70,{P(&candidates)});
        if (candidates.begin()!=candidates.local || candidates.capacity!=candidates.local+20) std::abort();
        for (U i=0;i<count;++i) space.Add(items[i].Obj(),Layer(i));
    }
    ~Original() {
        for (auto& item:items) space.Remove(item.Obj());
    }
    U Index(U p) const {
        for (U i=0;i<count;++i) if (p==items[i].Obj()) return i;
        std::abort();
    }
    void Update(U i,Point point,Box box) { space.Update(items[i].Obj(),&point,&box); }
    void Show() const {
        std::printf("H%u",U(hits.capacity-hits.first));
        for (auto* it=hits.first;it!=hits.last;++it)
            std::printf(" %u,%u,%x",it->type,Index(it->entity),floats::Bits(it->value));
        std::puts("");
    }
    void Query(Point center,Point other,float radius,U flags) {
        Call(0x83ed20,{P(&center),flags},{P(space.grid),P(&other),P(&candidates)});
        std::printf("L%u ",U(candidates.capacity-candidates.first));
        for (U p:candidates) std::printf("%u,",Index(p));
        space.Radius(&center,floats::Bits(radius),flags,&hits);
        Show();
    }
    void Insert() {
        Hit extra[8]{};
        for (U i=0;i<8;++i) extra[i]={i+10,items[i].Obj(),float(i)+.5f};
        hits.Clear();
        auto put=[&](U at,U first,U last) {
            Call(0x83eec0,{P(&hits)},{P(hits.first+at),P(extra+first),P(extra+last)});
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
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    spatial32::Prepare();
    return spatialhits::Run<spatialhits::Original>(argc,argv);
}
