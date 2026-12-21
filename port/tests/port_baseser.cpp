#include "baseser_fixture.h"
#include "../src/moho/AiBaseArchive.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/SkirmishBlueprint.h"

namespace baseser {
using namespace Moho;
using namespace gpg;
using namespace archive_fields;
using Base=AiSkirmishBase;
struct Native : ISpec {
    int NextBlueprintOrdinal() override { return 3; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    CAiBrain brain;
    RAiSkirmishBaseBlueprint bp{"base",this};
    static void Register() {
        STRATEGY_RegisterBases();
        STRATEGY_RegisterBases();
        SER_RunHelpers();
    }
    static void Finish() {
        Require(!TaskInstanceCount() && !TaskThreadInstanceCount() && !CAiBrain::InstanceCount());
    }
    std::unique_ptr<Base> Setup(Case d,bool read) {
        if (read && d.Owned()) return nullptr;
        auto base=std::make_unique<Base>();
        auto& s=*base->mState;
        if (read) {
            s.mUnitCounts["leftover"]=19;
            s.mName="preexisting long name";
            s.mBudget=std::make_unique<AiSkirmishResourceManager>();
            base->mResources=s.mBudget.get();
            return base;
        }
        s.mName=d.Name();
        s.mBrain=d.Brain()?&brain:nullptr;
        s.mBlueprint=d.Blueprint()?&bp:nullptr;
        auto init=[&](auto& job,U j) {
            if (!d.Present(j)) {
                job.reset();
                return;
            }
            job->mBrain=s.mBrain;
            job->mNext=d.Built()+j;
            job->mBaseName=d.Name();
        };
        init(s.mFactories,0);
        init(s.mEngineers,1);
        init(s.mFormations,2);
        if (d.Present(3)) {
            s.mBudget=std::make_unique<AiSkirmishResourceManager>();
            base->mResources=s.mBudget.get();
        }
        s.mActive=d.Active();
        s.mNaval=d.Naval();
        s.mNeedEngineer=d.Need();
        s.mMassBuilt=d.Built();
        s.mMassAllied=d.Allied();
        s.mEngineerCount=d.Engineers();
        s.mEngineerLimit=d.Limit();
        base->mIncomeWeight=d.Coordinate(0);
        s.mMassTarget=d.Coordinate(1);
        base->mPosition={d.Coordinate(2),d.Coordinate(3),d.Coordinate(4)};
        s.mRadius=d.Coordinate(5);
        s.mUnitCounts=d.Counts(false);
        for (U n=0;n<d.Slots();++n)
            s.mPositionSlots.push_back({int(n)-7,int(d.i)-13,d.Points(n,1)});
        for (U n=0;n<d.Resources();++n)
            s.mMassPoints.push_back({{int(d.Points(n,0)),int(d.Points(n,1)),int(d.Points(n,2)),int(d.Points(n,3))},
                                     EResourceType(n%3)});
        return base;
    }
    void Check(Base& base,Case d) {
        auto& s=*base.mState;
        auto ref=REF_MakeDynamic(s.mBlueprint);
        Require(ref.mType==RTYPE_Of<RAiSkirmishBaseBlueprint>() && ref.mObj==s.mBlueprint);
        Require(REF_UpcastStatic(ref,RTYPE_Of<RAiSkirmishBaseBlueprint>()).mObj==s.mBlueprint);
        Require(s.mBrain==(d.Brain()?&brain:nullptr) && s.mBlueprint==(d.Blueprint()?&bp:nullptr));
        Require(s.mName==d.Name() && s.mUnitCounts==d.Counts(true));
        Require(s.mActive==d.Active() && s.mNaval==d.Naval() && s.mNeedEngineer==d.Need());
        Require(s.mMassBuilt==d.Built() && s.mMassAllied==d.Allied());
        Require(s.mEngineerCount==d.Engineers() && s.mEngineerLimit==d.Limit());
        Require(base.mIncomeWeight==d.Coordinate(0) && s.mMassTarget==d.Coordinate(1));
        auto& v=base.mPosition;
        Require(v.x==d.Coordinate(2) && v.y==d.Coordinate(3) && v.z==d.Coordinate(4) && s.mRadius==d.Coordinate(5));
        Require(bool(s.mBudget)==d.Present(3) && base.mResources==s.mBudget.get());
        auto job=[&](const auto& entry,U j) {
            Require(bool(entry)==d.Present(j));
            if (entry) Require(entry->mBrain==s.mBrain && entry->mNext==d.Built()+j && entry->mBaseName==s.mName);
        };
        job(s.mFactories,0);
        job(s.mEngineers,1);
        job(s.mFormations,2);
        Require(s.mPositionSlots.size()==d.Slots() && s.mMassPoints.size()==d.Resources());
        for (U i=0;i<d.Slots();++i) {
            auto& slot=s.mPositionSlots[i];
            Require(slot.jumps==int(i)-7 && slot.step==int(d.i)-13 && slot.index==d.Points(i,1));
        }
        for (U n=0;n<d.Resources();++n) {
            auto& point=s.mMassPoints[n];
            Require(point.type==EResourceType(n%3));
            auto r=point.area;
            Require(U(r.x0)==d.Points(n,0) && U(r.y0)==d.Points(n,1) &&
                    U(r.x1)==d.Points(n,2) && U(r.y1)==d.Points(n,3));
        }
    }
    template<class A> void Transfer(A& a,std::unique_ptr<Base>& base,Case d) {
        constexpr bool read=std::is_same_v<A,BinaryReadArchive>;
        auto bind=[&](auto* p) {
            if constexpr (read) a.PreRegister(REF_MakeDynamic(p));
            else a.PreRegisterOwned(REF_MakeDynamic(p));
        };
        bind(&brain);
        bind(&bp);
        if (d.Owned()) TransferOwned(a,base);
        else if (d.Mode()==1) Field(a,*base);
        else if constexpr (read) RTYPE_Of<Base>()->mSerLoad(&a,base.get(),1,nullptr);
        else RTYPE_Of<Base>()->mSerSave(&a,base.get(),1,nullptr);
        if (!d.Extra()) return;
        auto* linked=read?nullptr:base->mState->mBlueprint;
        TransferUnowned(a,linked);
        Require(linked==base->mState->mBlueprint);
        auto extra=[&](auto& job) {
            if constexpr (!read) job=std::make_unique<typename std::decay_t<decltype(job)>::element_type>();
            TransferOwned(a,job);
            Require(job && !job->mBrain && job->mPeriod==50);
        };
        std::unique_ptr<AiFactorySkirmishManager> factory;
        std::unique_ptr<AiEngineerSkirmishManager> engineer;
        std::unique_ptr<AiFormSkirmishManager> form;
        extra(factory);
        extra(engineer);
        extra(form);
    }
    void Write(FILE* f,U i) {
        auto base=Setup({i},false);
        {
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,base,{i});
        }
        Case{i}.Alter(f);
    }
    void Read(FILE* f,U i) {
        auto base=Setup({i},true);
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,base,{i});
        }
        Check(*base,{i});
    }
};
} // namespace baseser

int main(int argc,char** argv) {
    try { return simarmy::Cases<baseser::Native>(argc>1?std::atoi(argv[1]):512,"baseser64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"baseser %s\n",e.what()); return 2; }
}