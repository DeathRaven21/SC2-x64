#include "creation_world.h"
#include "entity_set.h"
#include "../cmdadjacency_fixture.h"

namespace cmdadjacency {
using bvser32::Word;
struct Original : sitetest::Original {
    buildcheck::Blueprint local[nUnits];
    struct Carrier {
        U methods[2]{},table=P(methods),staging=0,queries=0;
        static U __thiscall CheckStage(U* self) { ++self[2];return self[1]; }
        Carrier() { methods[1]=P(reinterpret_cast<void*>(CheckStage)); }
    } carrier;
    void Begin(const Board& b) {
        world.Begin(sim.data,target,b);
        Rect2i area{2,4,14,13};
        std::memcpy(world.terrain.map+2,&area,16);
        for (U i=0;i<nUnits;++i) {
            auto& a=b.units[i];
            auto u=units[i].Obj();
            auto& model=local[i];
            model.data[0xdc/4]=0xf0202;
            std::memcpy(model.data+0x784/4,a.skirt,16);
            Word(u+0x19c)=model.Obj();Word(u+0x198)=a.id;
            Word(u+0x18c)=U(a.building)|(U(a.dead)<<8);
            Word(u+0x1b0)=a.enemy?P(this):0;
            Word(u+0x154)=a.layer;
            Word(u+0x758)=a.mobile?P(this):0;
            world.Update(units[i],a.p);
            Vector3 zero{};
            gpg::Sphere sphere{a.p,.875f};
            Word(u+0x1dc)=a.shape?Call(0x531110,{0,P(&sphere),P(&zero)},{P(shapes[i])}):0;
        }
        world.Sync();
    }
    bool Adjacent(U a,U b) {
        return Call(0x703e60,{a<nUnits?units[a].Obj():0},{b<nUnits?units[b].Obj():0})&255;
    }
    void Collect() {
        entityset32::Set result;
        Check(Call(0x704010,{},{P(&result),units[0].Obj()})==P(&result));
        Check(result.link==P(&result) && result.previous==P(&result));
        placement::Word((result.end-result.start)/4);
        for (U p=result.start;p!=result.end;p+=4)
            placement::Word(U((Word(p)-8-P(units))/sizeof(units[0])));
    }
    bool InMap(U i,float margin,bool full) {
        return Call(0x703700,{units[i].Entity(),U(full)},{Bits(margin)})&255;
    }
    U Platform(U flags) {
        Word(units[0].Obj()+0x77c)=flags&1?units[1].Obj()+4:0;
        Word(units[1].Obj()+0x864)=flags&2?P(&carrier.table):0;
        carrier.staging=bool(flags&4);carrier.queries=0;
        U result=Call(0x705860,{units[0].Obj()});
        Check(!result || result==units[1].Obj());
        return U(result!=0)+2*carrier.queries;
    }
    void Vectors() {
        spatial32::List<U,2> v;
        U values[9]{};
        for (U i=0;i<9;++i) values[i]=units[i].Obj();
        U n=0;
        for (U f:{0x705e70,0x705ec0,0x705f60}) for (U count:{1,4,2,9,0,3}) {
            Call(0x705f90,{P(&v)},{P(v.first),P(values),P(values+count)});
            Call(f,{0,0,0,0,P(&v)});
            Check(v.first==v.original && v.last==v.first && v.capacity==v.first+2);
            ++n;
        }
        Check(n==18);
    }
};
} // namespace cmdadjacency
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    aibrain32::Setup();
    buildcheck::Prepare();
    Call(0x10677f0);
    return cmdadjacency::Run<cmdadjacency::Original>(argc>1?std::atoi(argv[1]):4096);
}
