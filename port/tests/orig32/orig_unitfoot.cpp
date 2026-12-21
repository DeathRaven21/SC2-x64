#include "ai_occupancy.h"
#include "path_obstacles.h"
#include "sim_unit_map.h"
#include "classic_locale.h"
#include "../unitfoot_fixture.h"

namespace unitfoot {
using bvser32::Word;
struct Original {
    unit32::Unit unit;
    U sim[0xb70/4]{},p=unit.Obj();
    buildcheck::World world;
    buildcheck::Blueprint bp;
    unitmap32::DB<1> db;
    pathstamp32::Paths<2> paths;
    Original() {
        bp.vt[5]=0x5a7610;
        Word(p+0x1ac)=P(sim);Word(p+0x19c)=bp.Obj();
        sim[0x9cc/4]=P(&db);db.nodes[0].key=1;db.nodes[0].value=unit.Entity();
    }
    static unsigned char& Byte(U a) { return *reinterpret_cast<unsigned char*>(a); }
    void Begin(Case& c) {
        paths.Discard();
        world.Begin(sim,bp,c);
        sim[0x92c/4]=P(&paths.owner);
        for (U j=0;j<2;++j) paths.grid[j]={16,16,0,0,c.costs[j]};
        std::memcpy(reinterpret_cast<void*>(p+0xb0),&c.pos,12);
        Byte(p+0x18f)=c.alt;
        std::memcpy(bp.data+0xec/4,&c.alternate,16);
        bp.data[0x890/4]=P(c.stamp.data());
        bp.data[0x894/4]=P(c.stamp.data())+c.stamp.size();
        bp.data[0x7c8/4]=P(c.rects.data());bp.data[0x7cc/4]=P(c.rects.data())+4*c.rects.size();
    }
    void Add(Case& c) {
        Call(0x799df0,{0,0,0,0,0,p});
        Byte(p+0x9ab)=c.marked;
    }
    void Remove() { Call(0x79a0f0,{0,0,0,0,0,p}); }
    void CheckState(const Case& c) {
        c.Masks(paths.Count(),(Byte(p+0x9ac)&1)+2*Byte(p+0x9ab),world.storage[0x50174/4]&1);
        world.storage[0x50174/4]=0;
        for (U j=0;j<2;++j) {
            U bits=world.terrain.BitsAt(j);
            for (U i=0;i<dim;++i) placement::Word(Word(Word(bits)+4*i));
        }
    }
};
} // namespace unitfoot
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    bvser32::Redirect();
    buildcheck::Prepare();
    pathstamp32::Prepare();
    return unitfoot::Cases<unitfoot::Original>(argc,argv);
}
