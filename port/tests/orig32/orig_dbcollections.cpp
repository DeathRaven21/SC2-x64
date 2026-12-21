#include "entity_db_archive.h"
#include "../dbcollections_fixture.h"

namespace dbcollections {
using namespace bvser32;
struct Pool {
    U p;
    U Allocate() { return Call(0x403850,{0,p}); }
    void Release(U id) { Call(0x403880,{0,p},{id}); }
    void Update() { Call(0x4038c0,{},{p}); }
};
struct Original {
    unit32::Unit unit;
    unit32::Entity a,b;
    U slots[4]{a.Obj(),unit.Entity(),0,b.Obj()};
    U pools,list,entity,actor;
    Original() {
        Redirect();
        Register();
        unit32::RegisterUnits();
        dbarchive32::RegisterCollections();
        Call(0xb661b0);
        pools=bptest::Describe(0x154e360,12);
        list=bptest::Describe(0x154e3c8,12);
        entity=Lookup(0x1543018);
        actor=Lookup(0x1541984);
        Check(entity && actor);
    }
    ~Original() {
        bptest::ReleaseType(pools);
        bptest::ReleaseType(list);
        dbarchive32::FinishCollections();
    }
    void Bind(U p,bool reading) {
        for (U e:slots) if (e) {
            U ref[]{e==unit.Entity()?unit.Obj():e,e==unit.Entity()?actor:entity};
            if (reading) Call(0xb668c0,{0,0,0,0,0,p},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,p});
        }
    }
    void Save(FILE* f,U i) {
        Data d{i};
        dbarchive32::Database db;
        for (U j=0;j<d.Groups();++j) {
            U pool=db.Pool(d.Key(j));
            d.Fill(Pool{pool},j);
            alignas(8) U copy[0xcb0/4]{},ring[0xc88/4]{};
            Check(Call(0x76f980,{0,pool},{P(copy)})==P(copy));
            Check(Call(0x76f9f0,{0,0,0,0,P(ring)},{pool+0x28})==P(ring));
            Call(0x770630,{P(ring)},{P(ring)});
            Call(0x770630,{P(copy)+0x28},{P(ring)});
            Check(Word(P(copy)+0xca8)==0);
            d.Probe(Pool{P(copy)});
            Call(0x403cb0,{0,0,0,0,0,P(ring)});
            Call(0x403f30,{0,0,0,0,P(copy)});
        }
        for (U j=0;j<d.Count();++j) db.Append(slots[d.Slot(j)]);
        bptest::Lexical(pools,db.Pools());
        bptest::Lexical(list,db.Deferred());
        Writer w(f);
        Bind(P(&w),false);
        w.Write(pools,db.raw+3);
        w.Write(list,db.raw+8);
        db.Clear();
    }
    void Load(FILE* f,U i) {
        Data d{i};
        dbarchive32::Database db;
        db.Pool(1);
        db.Append(a.Obj());
        db.Append(b.Obj());
        Reader r(f);
        Bind(P(&r),true);
        r.Read(pools,db.raw+3);
        r.Read(list,db.raw+8);
        Check(db.raw[5]==d.Groups() && db.raw[10]==d.Count());
        U k=0;
        for (U node=Word(db.raw[9]);node!=db.raw[9];node=Word(node))
            Check(Word(node+8)==slots[d.Slot(k++)]);
        Check(k==d.Count());
        for (U j=0;j<d.Groups();++j) d.Probe(Pool{db.Pool(d.Key(j))});
        db.Clear();
    }
};
} // namespace dbcollections
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return entityser::Run<dbcollections::Original>(argc>1?std::atoi(argv[1]):512);
}
