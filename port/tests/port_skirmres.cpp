#include "skirmres_fixture.h"
#include "../src/moho/AiSkirmishResourceManager.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Sim.h"
#include "../src/moho/Unit.h"
#include "gpg/Log.h"
#include <windows.h>

namespace skirmres {
using namespace Moho;
using Key=ESkirmishResourceType;
using Resource=EEconResource;
struct Logger : gpg::LogTarget {
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::puts(text.c_str());
    }
};
struct Native {
    EntityDB db;
    Sim sim;
    Unit units[4];
    std::unique_ptr<AiSkirmishResourceManager> m;
    Native() {
        sim.mEntities=&db;
        for (U i=0;i<4;++i) {
            units[i].mConstant.mEntity={Id(i)};
            if (i!=3) Check(db.Index(units[i]));
        }
        units[1].mVariable.mUnknown115=true;
        m=std::make_unique<AiSkirmishResourceManager>(sim);
        Check(db.mEntitySets.mNext==&m->mFactories.Link());
        Check(db.mEntitySets.mPrev==&m->mProducers.Link());
    }
    ~Native() {
        m.reset();
        Check(db.mEntitySets.Empty());
    }
    void AddResource(U r) { m->AddResource(Resource(r)); }
    void Add(U key,U r,float pct,float cap) { m->AddType(Key(key),Resource(r),pct,cap); }
    void Cap(U key,U r,float v) { m->SetCap(Key(key),Resource(r),v); }
    void Percent(U key,U r,float v) { m->SetPercent(Key(key),Resource(r),v); }
    void Adjust(U key,U r,float v) { m->AdjustPercent(Key(key),Resource(r),v); }
    void FromCap(U key,U r,float v) { m->SetPercentFromCap(Key(key),Resource(r),v); }
    void Credit(float v,U key,U r) { m->Credit(v,Key(key),Resource(r)); }
    void Debit(float value,U r) { m->DebitSlush(value,Resource(r)); }
    void Distribute(float value,U r) { m->Distribute(value,Resource(r)); }
    void Fill(U r) { m->FillCaps(Resource(r)); }
    void Spend(float value,U key,U r) {
        float a,b;
        Value(Bits(m->Spend(value,Key(key),Resource(r),a,b)));
        Value(Bits(a)); Value(Bits(b));
    }
    void SpendSimple(float value,U key,U r) {
        Value(Bits(m->Spend(value,Key(key),Resource(r))));
    }
    void Reserve(U i,float mass,float energy,U key) {
        m->Reserve(units[i],mass,energy,Key(key));
    }
    void ShowReservation(U i) {
        Value(U(m->mReservations.size()));
        for (U r:{Energy,Mass}) {
            Value(Bits(m->Reserved(units[i],Resource(r))));
            Value(Bits(m->Reserved(Resource(r))));
        }
    }
    void Release(U i) { m->Release(units[i]); }
    void ReleaseId(U i) { m->Release(EntId{Id(i)}); }
    void Prune() { m->Prune(); }
    void Reconcile(float value,U r) { m->Reconcile(value,Resource(r)); }
    void Print() { m->PrintResourceData(); }
    void Show(U key,U r) {
        Value(Bits(m->Stored(Key(key),Resource(r))));
        Value(Bits(m->Available(Key(key),Resource(r))));
        Value(Bits(m->Available(Key(All),Resource(r))));
        if (m->mBudgets.size()==2 && r==Research) return;
        auto& b=*m->mBudgets.at(Resource(r));
        Value(b.mType);
        Value(b.MoreStored(Key(key),Key(Slush)));
        for (auto* table:{&b.mStored,&b.mPercent,&b.mCaps}) {
            Value(U(table->size()));
            for (auto& [k,v]:*table) {
                Value(k); Value(Bits(v));
            }
        }
    }
};
} // namespace skirmres

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    using namespace skirmres;
    Logger logger;
    gpg::GetLogBuffer()->AddTarget(&logger);
    Moho::SKIRMISH_RegisterEnums();
    Moho::AiSkirmishResourceManager empty;
    Check(empty.mBudgets.empty() && empty.mReservations.empty());
    return Run<Native>(argc,argv);
}
