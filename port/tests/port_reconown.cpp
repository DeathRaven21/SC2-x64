#include "reconown_fixture.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/IntelGrid.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/Sim.h"

namespace reconown {
using namespace Moho;
struct Native {
    SpatialDB grid{32,32};
    STIMap terrain{32,24};
    gpg::BitArray2D mask{32,32};
    BuildOccupancy map{terrain,mask,mask,&grid};
    EntityDB db;
    Sim sim;
    Native() { sim.mEntities=&db;sim.mOccupancy=&map; }
    void Assign(Constant first,Constant second) {
        auto refs=std::array{std::make_shared<int>(1),std::make_shared<int>(2)};
        auto make=[&](Constant v) {
            SSTIUnitConstantData c;
            c.mUnknown00=v.active;
            if (v.tag) {
                auto& ref=refs[v.tag-1];
                c.mStats={ref,reinterpret_cast<Stats<StatItem>*>(ref.get())};
            }
            c.mUnknown0C=v.fake;
            std::copy_n(v.weights,3,c.mValues.begin());
            c.mUnknown1C=v.ready;
            return c;
        };
        auto a=make(first),b=make(second);
        for (auto* v:{&b,&a}) {
            Check(&(a=*v)==&a && a.mStats==v->mStats);
            auto tag=!a.mStats?0:static_cast<void*>(a.mStats.get())==refs[0].get()?1u:2u;
            Constant{a.mUnknown00,tag,0,a.mUnknown0C,
                {a.mValues[0],a.mValues[1],a.mValues[2]},a.mUnknown1C}.Show();
            for (auto& r:refs) Print(U(r.use_count()));
        }
        a.mStats.reset();b.mStats.reset();
        for (auto& r:refs) Check(r.use_count()==1);
    }
    CIntelGrid* CreateGrid(U step,U count) {
        auto* g=new CIntelGrid(terrain,int(step));
        for (U k=0;k<count;++k) g->DelayRemoval({float(k),0,3},k+1,.5f);
        Print(g->Width());Print(g->Height());Print(U(g->Delayed().size()));
        return g;
    }
    void Grid(U step,U count,bool empty) {
        std::shared_ptr<CIntelGrid> src;
        auto copy=src;
        Check(!copy && !copy.use_count());
        src.reset(empty?nullptr:CreateGrid(step,count));
        std::weak_ptr<CIntelGrid> watch=src;
        Check(!std::get_deleter<int>(src));
        copy=src;
        Print(U(src.use_count()));
        copy.reset();
        Print(U(src.use_count()));
        Check(!watch.expired());
        src.reset();
        Check(watch.expired());
        std::unique_ptr<CIntelGrid> rollback(CreateGrid(step,count));
    }
    struct Shell : ReconBlip {
        explicit Shell(Sim& s) : ReconBlip(s) { Activate(s.mEntities->Allocate(0x30000000)); }
    };
    void Delete(U flag) {
        auto* b=new Shell(sim);
        auto id=b->mConstant.mEntity;
        CTask* task=b;
        Print(ReconBlip::InstanceCount());
        Check(db.Find(id)==b);
        if (flag) delete task;
        else {
            task->~CTask();
            ::operator delete(b);
        }
        Check(!db.Find(id));
        Print(ReconBlip::InstanceCount());
        sim.mStage958.Tick();
    }
};
} // namespace reconown
int main(int argc,char** argv) { return reconown::Run<reconown::Native>(argc,argv); }
