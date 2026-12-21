#include "ai_occupancy.h"
#include "../src/moho/CommandGroups.h"
#include <windows.h>

namespace buildcheck {
struct Native {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 1; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    World world;
    Sim sim;
    RUnitBlueprint bp{"target",&spec},other{"other",&spec};
    Unit units[count];
    CUnitMotion motion{units[0]};
    gpg::fastvector_n<Entity*,4> candidates;
    gpg::fastvector_n<SpatialHit,4> hits;
    Native() {
        other.mFootprint={2,2,15,0,0,-50,50};
        for (U j=0;j<count;++j) world.Add(units[j],other,Layer(j));
    }
    void Begin(const Board& b,U i) {
        world.Begin(sim,bp,b);
        for (U j=0;j<count;++j) {
            auto f=Flags(i,j);
            auto& u=units[j];
            u.mUnitMotion=(f&1) || i%3==1 ? &motion:nullptr;
            world.Update(u,Position(i,j));
        }
    }
    void Show() {
        Word(world.view.dirty);
        for (U j=0;j<2;++j) Word(world.terrain.Any(j,{0,0,dim,dim}));
    }
    void Mask(const Board& b) {
        for (bool value:{true,false}) {
            world.view.MarkFootprint(bp.mFootprint,b.area,value);
            Show();
            world.view.MarkFootprint(bp.mFootprint,SOCellPos{b.cell.x,b.cell.z},value);
            Show();
        }
    }
    U Index(Entity* p) const { return U(static_cast<Unit*>(p)-units); }
    void Query(Box box) {
        world.view.QueryBox(box,0x300,candidates);
        for (auto* p:candidates) std::printf("%u,",Index(p));
        world.view.QueryUnitBounds(box,hits);
        std::printf(" H%u:",unsigned(hits.capacity()));
        for (auto& h:hits) std::printf("%u,%u,%x ",h.type,Index(h.entity),Bits(h.value));
        hits.ResetStorage();
    }
    void Build(const Board& b) {
        auto target=bp.SkirtBounds({b.center.x,b.center.z});
        Word(world.view.OverlapsSkirt(target));
        for (auto* f:{&bp.mFootprint,&world.terrain.alternate}) {
            BuildSite out{};
            Word(world.view.CanBuild(bp,*f,{b.center.x,b.center.z},world.resources,out,
                                     b.allowWater,b.noMass ? &world.args:nullptr));
            Point(out.position);
            Word(out.layers);
        }
    }
    void Path(const Board& b) {
        SOCellPos p{b.cell.x,b.cell.z},q{b.end.x,b.end.z};
        for (auto* grid:{&world.land,&world.water}) {
            auto s=ClampPathCell(*grid,p);
            Word(unsigned(std::uint16_t(s.x))|(unsigned(std::uint16_t(s.z))<<16));
            Word(grid->ContainsLocal(p));
            Word(grid->ContainsInterior(p));
            Word(grid->Blocked(p,q));
        }
        for (bool water:{false,true}) {
            auto check=[&](gpg::Rect2i area) {
                bool clear=PathClearForBuild(sim,area,water);
                if (clear!=PathClearForBuild(sim.mPathGrids,sim.mWaterChecks,area,water) ||
                    PathClearForBuild(nullptr,sim.mWaterChecks,area,water)) std::abort();
                Word(clear);
            };
            check(b.area);
            check({0,0,15,15});
            check({p.x,p.z,q.x,q.z});
        }
    }
};
} // namespace buildcheck

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return buildcheck::Run<buildcheck::Native>(argc>1 ? std::atoi(argv[1]):2048);
}
