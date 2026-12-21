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
    Point First() { return query.First<Point>(); }
};
} // namespace positionthreat

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    return positionthreat::Cases<positionthreat::Original>(argc,argv);
}
