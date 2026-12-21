#include "ai_brain_lua.h"
#include "spatial_entities.h"
#include "catalog_tree.h"
#include "statvalues.h"
#include "unit_runtime.h"
#include "../aicondreclaim_fixture.h"

namespace reclaim {
struct Original {
    struct Layer {
        std::uint16_t width=size,height=size;
        U spare=0,origin=0;
        Byte* grid=nullptr;
    };
    script32::State vm;
    aibrain32::Brain brain;
    aibrain32::Sim sim;
    spatial32::Space space{size,size};
    Byte land[size*size]{},water[size*size]{};
    Layer layers[2];
    U pointers[2]{},holders[5]{},catalog[5]{0,P(holders),P(holders+5)},owner=P(catalog);
    alignas(8) U props[N][0x2f0/4]{},base[0xb8/4]{},strategy[0xfc/4]{},status[0x118/4]{};
    rulecatalog::Tree names;
    Original() {
        for (U j=0;j<N;++j) {
            unit32::SetupEntity(P(props[j]));
            if (j!=1) props[j][0]=0x137bf74;
            space.Add(P(props[j]),Mask(j));
        }
        sim.data[0x928/4]=P(&space);
        sim.data[0x92c/4]=P(&owner);
        sim.data[0x8dc/4]=P(vm.wrapper);
        bvser32::Word(0x18ca52c)=P(&sim);
        layers[0].grid=land; layers[1].grid=water;
        pointers[0]=P(layers);pointers[1]=P(layers+1);
        brain.At(0xcc)=P(&sim);
        brain.At(0xd4)=P(strategy);
        strategy[0x4c/4]=P(&brain);
        names.Add("INITIAL",base);
        names.Add("expansion",base);
        names.Finish(P(strategy)+0x54);
        Call(0x928380,{0,0,0,0,P(status)});
        status[0xe8/4]=status[4]=6;
    }
    ~Original() {
        for (auto& p:props) space.Remove(P(p));
        Call(0x927b40,{P(status)});
        brain.At(0xd4)=0;
        bvser32::Word(0x18ca52c)=0;
    }
    void Update(U j,Point p,Box b,float mass) {
        std::memcpy(props[j]+0x2cc/4,&mass,4);
        space.Update(P(props[j]),&p,&b);
    }
    bool CheckRule(Trial t,U mode) {
        *reinterpret_cast<Byte*>(0x18ca50d)=Byte(mode&1);
        holders[1]=(mode&2) ? 0:P(pointers);
        holders[4]=(mode&2) ? 0:P(pointers+1);
        auto p=t.Base();
        auto radius=t.Radius();
        std::memcpy(base+0xa0/4,&p,12);
        std::memcpy(base+0xac/4,&radius,4);
        auto& name=*reinterpret_cast<stats32::Text*>(status+0xf0/4);
        auto& own=*reinterpret_cast<stats32::Text*>(base+0x4c/4);
        stats32::Init(name,t.Name());
        stats32::Init(own,t.Name());
        bool result=Call(0x928c50,{},{P(status),P(&brain),0})&255;
        stats32::Take(own);
        stats32::Take(name);
        return result;
    }
};
} // namespace reclaim

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    spatial32::Prepare();
    return reclaim::Cases<reclaim::Original>(argc,argv);
}
