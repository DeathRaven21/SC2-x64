#include "spatial_entities.h"
#include "unit_runtime.h"
#include "../segmenthits_fixture.h"

#include <initializer_list>

namespace spatialhits {
using namespace spatial32;
struct SegmentHit { U entity; Point position; float distance; };
struct Original {
    Space space{64,64};
    unit32::Entity items[count];
    List<SegmentHit,4> hits;
    List<Hit,4> contacts;
    U primitives[count][19]{};
    Original() {
        for (U i=0;i<count;++i) space.Add(items[i].Obj(),Layer(i));
    }
    ~Original() {
        for (auto& item:items) space.Remove(item.Obj());
    }
    U Index(U p) const {
        for (U i=0;i<count;++i) if (p==items[i].Obj()) return i;
        std::abort();
    }
    void Update(U i,Point point,float radius,Box box) {
        Point zero{};
        Sphere s{point,radius};
        OBox ob{point,{{1,0,0},{0,1,0},{0,0,1}},{radius,radius,radius}};
        U shape=P(primitives[i]);
        if (i%9==0) shape=0;
        else if (i%2) Call(0x531110,{0,P(&s),P(&zero)},{shape});
        else Call(0x531320,{P(&ob),0,0,0,shape,P(&zero)});
        *reinterpret_cast<U*>(items[i].Obj()+0x1d4)=shape;
        space.Update(items[i].Obj(),&point,&box);
        if (i==11) { box.low.y+=50;box.high.y+=50; }
        std::memcpy(reinterpret_cast<void*>(items[i].Obj()+0x24c),&box,sizeof box);
    }
    void Show() const {
        std::printf("H%u ",U(hits.capacity-hits.first));
        for (auto* it=hits.first;it!=hits.last;++it) {
            floats::Print(Index(it->entity));
            floats::Print(it->position);
            floats::Print(it->distance);
        }
        std::puts("");
    }
    void Query(Point a,Point b,U flags) {
        Call(0x83e740,{0,0,0,0,P(&hits)},{P(&space),flags,P(&a),P(&b)});
        Show();
        for (U i:{1u,2u,26u}) {
            Call(0x83e570,{},{P(&space),flags,items[i].Obj(),P(&contacts)});
            std::printf("C%u ",U(contacts.capacity-contacts.first));
            for (auto& hit:contacts) {
                floats::Print(Index(hit.type));
                floats::Print(Index(hit.entity));
                floats::Print(hit.value);
            }
            std::putchar('\n');
        }
    }
    void Insert() {
        SegmentHit extra[8]{};
        for (U i=0;i<8;++i) extra[i]={items[i].Obj(),{float(i),-1,3.5f},float(i)+.5f};
        List<SegmentHit,10> scratch;
        scratch.first=scratch.last=scratch.capacity=scratch.original=nullptr;
        Call(0x78de10,{P(&scratch)});
        auto dump=[&] {
            U count=Call(0x78de60,{P(&scratch)});
            floats::Print(count);
            floats::Print(U(scratch.capacity-scratch.first));
            floats::Print(U(scratch.first==scratch.local));
            for (U i=0;i<count;++i) {
                auto ptr=Call(0x78de80,{i,P(&scratch)});
                floats::Print(reinterpret_cast<SegmentHit*>(ptr)->distance);
            }
        };
        dump();
        for (U j=0;j<2;++j) {
            Call(0x83efe0,{P(&scratch)},{P(scratch.last),P(extra),P(extra+6)});
            dump();
        }
        Call(0x78de30,{0,0,0,0,P(&scratch)});
        dump();
        Call(0x83efe0,{P(&scratch)},{P(scratch.last),P(extra+1),P(extra+4)});
        Call(0x78de30,{0,0,0,0,P(&scratch)});
        dump();
        // WeaponBeam uses a 50-hit list and erases the current candidate
        // in place, preserving the iterator when the tail moves down.
        List<SegmentHit,50> beam;
        beam.first=beam.last=beam.capacity=beam.original=nullptr;
        Call(0x7e6740,{P(&beam)});
        for (U n:{0u,5u,6u,7u}) {
            for (U j=0;j<n;++j)
                Call(0x83efe0,{P(&beam)},{P(beam.last),P(extra),P(extra+8)});
            U total=U(beam.last-beam.first);
            floats::Print(U(beam.capacity-beam.first));
            floats::Print(U(beam.first==beam.local));
            for (U i:{total,total/2,0u,total>2?total-3:0u}) {
                auto* at=beam.first+i;
                if (Call(0x7e6700,{0,0,0,0,P(at)},{P(&beam)})!=P(at)) std::abort();
                floats::Print(U(beam.last-beam.first));
            }
            for (auto& hit:beam) {
                floats::Print(Index(hit.entity));
                floats::Print(hit.position);
                floats::Print(hit.distance);
            }
            Call(0x7e6760,{0,0,0,0,P(&beam)});
            if (beam.first!=beam.local || beam.last!=beam.first || beam.capacity!=beam.first+50) std::abort();
        }
        hits.Clear();
        auto put=[&](U at,U first,U last) {
            Call(0x83efe0,{P(&hits)},{P(hits.first+at),P(extra+first),P(extra+last)});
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
    return spatialhits::Segments<spatialhits::Original>(argc,argv);
}
