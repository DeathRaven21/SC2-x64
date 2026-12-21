#include "reconqueries_fixture.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/IntelGrid.h"
#include "../src/moho/ReconBlip.h"

namespace queries {
using namespace Moho;

// Count the control block separately from the last grid owner.
template<class T> struct Counter {
    using value_type=T;
    U* freed;
    explicit Counter(U& end) : freed(&end) {}
    template<class V> Counter(Counter<V> other) : freed(other.freed) {}
    T* allocate(std::size_t n) { return std::allocator<T>{}.allocate(n); }
    void deallocate(T* p,std::size_t n) {
        ++*freed;
        std::allocator<T>{}.deallocate(p,n);
    }
};

struct Native {
    using Box=draw::Box3f;
    Unit units[contacts];
    ReconBlip blips[contacts];
    CAiReconDBImpl db;
    STIMap map{16,16};
    void Place(U j,Vec p,const Box& b,const gpg::Sphere& s,U mode) {
        blips[j].mPendingCoords.position=p;
        auto& unit=units[j];
        blips[j].mSource.Set(mode<2 ? nullptr : &unit);
        if (mode==2) { unit.mSpatial.reset(); return; }
        auto& spatial=unit.mSpatial;
        if (!spatial) spatial=std::make_unique<EntitySpatialState>();
        auto& shape=spatial->collision;
        if (mode<4) shape.reset();
        else if (mode&1) shape=std::make_unique<DColPrimBox>(b,Vec{});
        else shape=std::make_unique<DColPrimSphere>(s,Vec{});
    }
    void Find(const U* order,U n,const Vec& center,float radius,const Box& box,U prefix) {
        db.mOrdered.clear();
        for (U j=0;j<n;++j) db.mOrdered.push_back(&blips[order[j]]);
        gpg::fastvector_n<ReconBlip*,2> out;
        out.resize(prefix,nullptr);
        auto dump=[&] {
            Show(U(out.size()));
            Show(U(out.capacity()));
            for (auto* v:out) Show(v ? U(v-blips)+1 : 0);
        };
        db.CollectBlips(center,radius,out);
        dump();
        db.CollectBlips(box,out);
        dump();
    }
    void Release(U i) {
        U disposed=0,destroyed=0;
        std::weak_ptr<CIntelGrid> weak;
        auto active=std::make_unique<CAiReconDBImpl>();
        if (i%4) {
            active->mGrids[0]=std::shared_ptr<CIntelGrid>(new CIntelGrid(map,2),
                [&](CIntelGrid* p) { ++disposed; delete p; },Counter<CIntelGrid>(destroyed));
            if (i&4) weak=active->mGrids[0];
        }
        auto grid=active->mGrids[0];
        if (i%4==1) active->mGrids[0].reset();
        grid.reset();
        Released(U(active->mGrids[0].use_count()),disposed,destroyed);

        Entity entity;
        for (U j=0;j<i%8;++j) {
            SReconKey key(j%3);
            key.mSource.Set(&entity);
            active->mBlips.emplace(key,&blips[j]);
        }
        WeakLink links[3];
        for (auto& link:links) link.Set(&entity.CScriptObject::mWeakHead);
        auto erase=i%3;
        links[erase].UnlinkFromChain();
        for (auto* p=entity.CScriptObject::mWeakHead;p;p=p->mNext)
            for (U j=0;j<3;++j) if (p==links+j) Show(j);
        for (U j=0;j<3;++j) if (j!=erase) links[j].UnlinkFromChain();
        Show(U(active->mBlips.size()));
        std::unique_ptr<IAiReconDB> base=std::move(active);
        base.reset();
        Check(!entity.CScriptObject::mWeakHead);
        weak.reset();
        Released(0,disposed,destroyed);
    }
};
} // namespace queries

int main(int argc,char** argv) {
    return queries::Run<queries::Native>(argc>1 ? std::atoi(argv[1]) : 1024);
}
