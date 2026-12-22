#include "aicondthreat_host.h"
#include "position_query.h"
#include "../positionthreat_fixture.h"

namespace positionthreat {
struct Original : aicondthreat::Original {
    query32::Query query{P(&brain)};
    int Value(Point a,Point b,bool path,int type,int ring) {
        if (path) return S(Call(0x82e240,{},{ValueMap(),P(&a),P(&b),1,U(type),~0u}));
        return S(Call(0x82e110,{P(&b),ValueMap()},{U(ring),1,U(type),~0u}));
    }
    U ValueMap() { return influence32::Map::Value(); }
    void Begin(const std::vector<Point>& v) { query.Reset();query.Set(v); }
    void Add(Rule r) {
        if (r.path) {
            auto p=r.origin;
            Call(r.minimum ? 0x856900:0x856a20,{0,0,U(r.type),0,0,query.p},
                 {Bits(p.x),Bits(p.y),Bits(p.z),U(r.threshold)});
        } else {
            Call(r.minimum ? 0x8566d0:0x8567f0,{0,0,0,0,U(r.threshold)},
                 {query.p,U(r.type),U(r.ring)});
        }
    }
    void Order(U type,U ring,bool high,bool heap) {
        U first=query.storage[5],last=query.storage[6],b=P(&brain),map=ValueMap();
        U cmp[5]{};
        Require(Call(high ? 0x856070:0x855fd0,{b,0,0,0,P(cmp)},{type,ring})==P(cmp));
        Require(cmp[0]==b && !cmp[1] && cmp[2]==ring && cmp[3]==type && cmp[4]==map);
        if (!heap) Call(high ? 0x856500:0x8564b0,{query.p},{type,0,ring});
        else if (high && (type&1)) {
            Call(0x85ce10,{},{first,last,b,0,ring,type,map});
            for (U tail=last;tail>first;tail-=12)
                Call(0x860820,{},{first,tail,b,0,ring,type,map});
        } else Call(high ? 0x85ac90:0x85aa80,{},{first,last,0,b,0,ring,type,map});
        for (;first<last;first+=12) std::printf(" %u",U(reinterpret_cast<Point*>(first)->y));
    }
    Point First() { return query.First<Point>(); }
};
} // namespace positionthreat

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    return positionthreat::Cases<positionthreat::Original>(argc,argv);
}
