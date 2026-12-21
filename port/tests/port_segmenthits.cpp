#include "segmenthits_fixture.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Entity.h"
#include "../src/moho/EntitySpatial.h"

#include <initializer_list>

namespace spatialhits {
using namespace Moho;
static gpg::Vector3 V(Point p) { return {p.x,p.y,p.z}; }
struct Native {
    SpatialDB db{64,64};
    STIMap terrain{64,64};
    gpg::BitArray2D mask{64,64};
    BuildOccupancy space{terrain,mask,mask,&db};
    Entity items[count];
    gpg::fastvector_n<SpatialSegmentHit,4> hits;
    gpg::fastvector_n<SpatialEntityHit,4> contacts;
    Native() {
        for (U i=0;i<count;++i) {
            auto& s=items[i].mSpatial;
            s=std::make_unique<EntitySpatialState>();
            s->entry=std::make_unique<SpatialEntry>(db,Layer(i),items+i);
        }
    }
    void Update(U i,Point p,float r,Box box) {
        auto& state=*items[i].mSpatial;
        gpg::Sphere s{V(p),r};
        draw::Box3f ob{V(p),{{1,0,0},{0,1,0},{0,0,1}},{r,r,r}};
        if (i%9==0) state.collision.reset();
        else if (i%2) state.collision=std::make_unique<DColPrimSphere>(s,gpg::Vector3{});
        else state.collision=std::make_unique<DColPrimBox>(ob,gpg::Vector3{});
        items[i].mVariable.mTransform28.position=V(p);
        state.entry->Update({V(box.low),V(box.high)});
        if (i==11) { box.low.y+=50;box.high.y+=50; }
        state.bounds={V(box.low),V(box.high)};
    }
    void Show() const {
        std::printf("H%u ",U(hits.capacity()));
        for (const auto& hit:hits) {
            floats::Print(U(hit.entity-items));
            floats::Print(hit.position);
            floats::Print(hit.distance);
        }
        std::puts("");
    }
    void Query(Point a,Point b,U flags) {
        space.QuerySegment(V(a),V(b),flags,hits);
        Show();
        for (U i:{1u,2u,26u}) {
            space.QueryEntity(items[i],flags,contacts);
            std::printf("C%u ",U(contacts.capacity()));
            for (const auto& hit:contacts) {
                floats::Print(U(hit.source-items));
                floats::Print(U(hit.entity-items));
                floats::Print(hit.value);
            }
            std::putchar('\n');
        }
    }
    void Insert() {
        SpatialSegmentHit extra[8]{};
        for (U i=0;i<8;++i) extra[i]={items+i,{float(i),-1,3.5f},float(i)+.5f};
        gpg::fastvector_n<SpatialSegmentHit,10> scratch;
        auto dump=[&] {
            floats::Print(U(scratch.size()));
            floats::Print(U(scratch.capacity()));
            floats::Print(U(scratch.begin()==scratch.mInline));
            for (U i=0;i<scratch.size();++i) floats::Print(scratch[i].distance);
        };
        dump();
        for (U j=0;j<2;++j) {
            scratch.InsertRange(scratch.end(),extra,extra+6);
            dump();
        }
        scratch.ResetStorage();
        dump();
        scratch.InsertRange(scratch.end(),extra+1,extra+4);
        scratch.ResetStorage();
        dump();
        gpg::fastvector_n<SpatialSegmentHit,50> beam;
        for (U n:{0u,5u,6u,7u}) {
            for (U j=0;j<n;++j) beam.InsertRange(beam.end(),extra,extra+8);
            U total=U(beam.size());
            floats::Print(U(beam.capacity()));
            floats::Print(U(beam.begin()==beam.mInline));
            for (U i:{total,total/2,0u,total>2?total-3:0u}) {
                auto* at=beam.begin()+i;
                if (at!=beam.end()) beam.EraseRange(at,at+1);
                floats::Print(U(beam.size()));
            }
            for (auto& hit:beam) {
                floats::Print(U(hit.entity-items));
                floats::Print(hit.position);
                floats::Print(hit.distance);
            }
            beam.ResetStorage();
            if (beam.begin()!=beam.mInline || !beam.empty() || beam.capacity()!=50) std::abort();
        }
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
    return spatialhits::Segments<spatialhits::Native>(argc,argv);
}
