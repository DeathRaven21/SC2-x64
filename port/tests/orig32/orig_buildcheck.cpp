#include "ai_occupancy.h"
#include "classic_locale.h"

namespace buildcheck {
struct Original {
    World world;
    U sim[0x940/4]{};
    Blueprint bp,other;
    unit32::Unit units[count];
    spatial32::List<U,4> candidates;
    spatial32::List<spatial32::Hit,4> hits;
    Original() {
        Footprint footprint{2,2,15,0,0,-50,50};
        std::memcpy(other.data+0xdc/4,&footprint,sizeof(footprint));
        for (U j=0;j<count;++j) world.Add(units[j],other,Layer(j));
    }
    ~Original() {
        for (auto& u:units) world.grid.Remove(u.Entity());
    }
    void Begin(const Board& b,U i) {
        world.Begin(sim,bp,b);
        for (U j=0;j<count;++j) {
            auto f=Flags(i,j);
            bvser32::Word(units[j].Obj()+0x758)=(f&1) || i%3==1 ? P(units):0;
            world.Update(units[j],Position(i,j));
        }
        world.Sync();
    }
    void Show() {
        Word(world.storage[0x50174/4]);
        for (U j=0;j<2;++j) Word(world.terrain.Any(j,{0,0,dim,dim}));
    }
    void Mask(const Board& b) {
        for (bool v:{true,false}) {
            Call(v ? 0x83d9c0:0x83da70,{bp.Obj(),0,0,0,P(&b.area)},{world.Obj()});
            Show();
            Call(v ? 0x83da20:0x83dad0,{bp.Obj(),0,P(&b.cell)},{world.Obj()});
            Show();
        }
    }
    U Index(U p) { return (p-units[0].Entity())/sizeof(unit32::Unit); }
    void Query(Box box) {
        Call(0x83db20,{},{world.Obj(),0x300,P(&box),P(&candidates)});
        for (auto p:candidates) std::printf("%u,",Index(p));
        Call(0x83db50,{},{world.Obj(),P(&box),P(&hits)});
        std::printf(" H%u:",unsigned(hits.capacity-hits.first));
        for (auto& h:hits) std::printf("%u,%u,%x ",h.type,Index(h.entity),Bits(h.value));
        Call(0x632690,{0,0,0,0,P(&hits)});
        Check(hits.first==hits.last && hits.first==hits.original);
    }
    void Build(const Board& b) {
        Rect2f target{};
        Call(0x591b20,{P(&b.center),P(&target)},{bp.Obj()});
        Word(Call(0x83c630,{},{world.Obj(),P(&target)})&255);
        for (auto* f:{&b.primary,&b.alternate}) {
            Site out{};
            Word(Call(0x83cca0,{bp.Obj(),0,0,0,P(&out)},{world.Obj(),P(f),P(&b.center),b.allowWater})&255);
            Point(out.position);
            Word(out.layers);
        }
    }
    void Path(const Board& b) {
        U p,q;
        std::memcpy(&p,&b.cell,4);
        std::memcpy(&q,&b.end,4);
        for (auto* grid:{&world.land,&world.water}) {
            U s=0;
            Check(Call(0xb54a70,{P(&s),0,P(grid)},{p})==P(&s));
            Word(s);
            Word(Call(0xb54b00,{0,0,P(grid)},{p})&255);
            Word(Call(0xb54b40,{0,0,P(grid)},{p})&255);
            Word(Call(0xb55d50,{0,0,0,0,0,P(grid)},{p,q})&255);
        }
        for (bool water:{false,true}) {
            auto test=[&](Rect2i r) {
                Word(Call(0x83b210,{},{U(r.x0),U(r.y0),U(r.x1),U(r.y1),water})&255);
            };
            test(b.area);
            test({0,0,15,15});
            test({b.cell.x,b.cell.z,b.end.x,b.end.z});
        }
    }
};
} // namespace buildcheck

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    bvser32::Redirect();
    buildcheck::Prepare();
    return buildcheck::Run<buildcheck::Original>(argc>1 ? std::atoi(argv[1]):2048);
}
