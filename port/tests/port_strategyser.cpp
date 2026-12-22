#include "strategyser_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/AiStrategyArchive.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/ArmyImpl.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "gpg/RSharedPointerType.h"

namespace strategyser {
using namespace Moho;
using namespace gpg;
using namespace archive_fields;
using Manager=AiSkirmishStrategicManager;
using Team=AiSkirmishTeamManager;
using EventManager=AiSkirmishEventManager;
using Defense=AiSkirmishDefensivePoint;
using Budget=AiSkirmishResourceManager;
using Intel=AiSkirmishIntelData;
using Eval=Manager::AttackTarget;
struct Native : ISpec {
    int NextBlueprintOrdinal() override { return 4; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    CAiBrain brain;
    RAiSkirmishArchetypeBlueprint bp{"plan",this};
    static void CheckType(Manager& m) {
        auto* type=RTYPE_Of<Manager>();
        auto script=static_cast<CScriptObject*>(&m);
        auto task=static_cast<CTask*>(&m);
        Require(script->GetClass()==type && script->GetDerivedObjectRef().mObj==&m);
        for (auto ref:{REF_MakeDynamic(script),REF_MakeDynamic(task),REF_MakeDynamic(&m)}) {
            Require(ref.mType==type && ref.mObj==&m);
            Require(REF_UpcastStatic(ref,RTYPE_Of<CTask>()).mObj==task);
            Require(REF_UpcastStatic(ref,RTYPE_Of<CScriptObject>()).mObj==script);
        }
    }
    static void Register() {
        CArmyImpl::RegisterArchive();
        STRATEGY_RegisterArchive();
        STRATEGY_RegisterArchive();
        SER_RunHelpers();
        auto* t=bptest::Describe<Manager>();
        Require(t->mVersion==2 && t->mSerLoadConstruct);
        Manager empty;
        CheckType(empty);
        auto& bases=empty.mBases;
        decltype(empty.mBases)::iterator nodes[10]{};
        nodes[0]=bases.end();
        bool seen[10]{};
        U size=0;
        for (auto h:inserts) {
            auto result=bases.emplace_hint(nodes[h.before],h.Name(),nullptr);
            Require(result==bases.find(h.Name()));
            if (seen[h.key]) Require(nodes[h.key]==result);
            else { seen[h.key]=true;nodes[h.key]=result;++size; }
            Require(bases.size()==size);
            auto current=bases.end();
            for (U j=9;j>0;--j) if (seen[j]) Require(--current==nodes[j]);
        }
    }
    static void Finish() {
        Require(!TaskInstanceCount() && !TaskThreadInstanceCount() && !CAiBrain::InstanceCount());
    }
    void Fill(Manager& m,CTaskStage& stage,Plan d) {
        m.mBrain=&brain;
        stage.NewThread(&m,false)->mPending=d.Delay();
        m.mArchetype=d.HasPlan()?&bp:nullptr;
        for (U j=0;j<d.NumBases();++j) m.mBases[d.Name(j)]=nullptr;
        if (d.Events()) {
            auto& e=*(m.mEvents=std::make_unique<EventManager>());
            e.mBrain=&brain;
            e.mPeriod=205+d.i;
            stage.NewThread(&e,false)->mPending=d.Delay()+2;
        }
        for (U j=0;j<d.NumPoints();++j) {
            auto& point=*m.mOwnedPoints.emplace_back(std::make_unique<Defense>(d.Position<Vector3>(j)));
            point.mOccupied=d.Flag(j);
            m.mDefensivePoints.push_back(&point);
        }
        if (d.Cells()) m.mResources=std::make_unique<Budget>();
        m.mFlags=d.Maps().Seed<strategymaps::Flags>(nullptr,true);
        m.mExpansionCount=d.Expansions();
        m.mScoutPoints.resize(d.Points().IntelCount());
        for (U j=0;j<m.mScoutPoints.size();++j) d.Points().FillIntel(m.mScoutPoints[j],j);
        m.mTargetTicks=d.Countdown(1);
        m.mLeaderTicks=d.Countdown(2);
        m.mThreatTicks=d.Countdown(3);
        if (d.Team()) {
            m.mTeamOwner=std::make_shared<Team>();
            m.mTeam=m.mTeamOwner.get();
            m.mTeam->mLeader=d.i+12;
            m.mTeam->mTarget=d.i+10;
        }
        m.mTargetPreference=ESkirmishTargPref(d.Flag(2));
        m.mNeedRadar=d.Flag(3);
        m.mDifficulty=d.Countdown(4);
        m.mClearExpansionPosition=d.Position<Vector3>(17);
        m.mAttackTargets.resize(d.Points().Count());
        for (U j=0;j<m.mAttackTargets.size();++j) d.Points().Fill(m.mAttackTargets[j],j);
        m.mAttackOrigin=d.Position<Vector3>(19);
        m.mSharedInstances=d.Maps().Seed<strategymaps::Counts>(nullptr,false);
        m.AddInstance("unit");
        m.mUnknownEC=d.Flag(4);
        m.mStartupTarget=d.Countdown(5);
        m.mStartupCount=d.Countdown(6);
        m.mUseAlternateBehaviors=d.Flag(5);
    }
    void Verify(Manager& m,CTaskStage& stage,Plan d,const std::shared_ptr<Team>& alias) {
        CheckType(m);
        auto check=[&](CTask* actor,int delay) {
            auto* t=actor->mThread;
            Require(t && t->mTaskTop==actor && !actor->mOwned && t->mStage==&stage && t->mPending==delay);
        };
        Require(m.mBrain==&brain && m.mArchetype==(d.HasPlan()?&bp:nullptr));
        check(&m,d.Delay());
        Require(m.mBases.size()==d.NumBases()+unsigned(!d.Owned()));
        for (U j=0;j<d.NumBases();++j) Require(!m.mBases.at(d.Name(j)));
        Require(bool(m.mEvents)==d.Events());
        if (m.mEvents) {
            Require(m.mEvents->mBrain==&brain && m.mEvents->mPeriod==205+d.i);
            check(m.mEvents.get(),d.Delay()+2);
        }
        Require(m.mOwnedPoints.size()==d.NumPoints() && m.mDefensivePoints.size()==d.NumPoints());
        for (U j=0;j<d.NumPoints();++j) {
            auto& point=*m.mDefensivePoints[j];
            d.CheckPos(point.mPosition,j);
            Require(point.mOccupied==d.Flag(j) && &point==m.mOwnedPoints[j].get());
        }
        Require(bool(m.mResources)==d.Cells() && m.mExpansionCount==d.Expansions());
        Require(m.mFlags==d.Maps().Seed<strategymaps::Flags>(nullptr,true));
        Require(m.mScoutPoints.size()==d.Points().IntelCount());
        for (U j=0;j<m.mScoutPoints.size();++j) d.Points().CheckIntel(m.mScoutPoints[j],j);
        Require(m.mTargetTicks==d.Countdown(1) && m.mLeaderTicks==(d.Version()?d.Countdown(2):101));
        Require(m.mThreatTicks==(d.Version()?d.Countdown(3):102));
        Require(bool(alias)==d.Team() && m.mTeam==(d.Version()?alias.get():nullptr));
        if (alias) Require(alias->mLeader==d.i+12 && alias->mTarget==d.i+10);
        Require(m.mTeamOwner.get()==m.mTeam);
        Require(m.mTargetPreference==int(d.Version()>1?d.Flag(2):true));
        Require(m.mNeedRadar==(d.Version()>1?d.Flag(3):false));
        Require(m.mDifficulty==d.Countdown(4));
        d.CheckPos(m.mClearExpansionPosition,17);
        Require(m.mAttackTargets.size()==d.Points().Count());
        for (U j=0;j<m.mAttackTargets.size();++j) d.Points().Check(m.mAttackTargets[j],j);
        d.CheckPos(m.mAttackOrigin,19);
        auto expected=d.Maps().Seed<strategymaps::Counts>(nullptr,false);
        expected.emplace("unit",1);
        Require(m.mSharedInstances==expected);
        m.RemoveInstance("unit");
        Require(m.mSharedInstances.at("unit")==0);
        Require(m.mUnknownEC==d.Flag(4) && m.mStartupTarget==d.Countdown(5));
        Require(m.mStartupCount==d.Countdown(6) && m.mUseAlternateBehaviors==d.Flag(5));
    }
    template<class A> void Transfer(A& a,CTaskStage& stage,std::unique_ptr<Manager>& m,Plan d) {
        if (d.StageFirst()) Field(a,stage);
        if (d.Owned()) TransferOwned(a,m);
        else if (d.Mode()<4) Field(a,*m);
        else if constexpr (std::is_same_v<A,BinaryWriteArchive>)
            RTYPE_Of<Manager>()->mSerSave(&a,m.get(),int(d.Version()),nullptr);
        else RTYPE_Of<Manager>()->mSerLoad(&a,m.get(),int(d.Version()),nullptr);
        if (!d.StageFirst()) Field(a,stage);
    }
    void Write(FILE* f,U i) {
        Plan d{i};
        auto m=std::make_unique<Manager>();
        CTaskStage stage;
        Fill(*m,stage,d);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto ref:{REF_MakeDynamic(&stage),REF_MakeDynamic(&brain),REF_MakeDynamic(&bp)})
            a.PreRegisterOwned(ref);
        if (!d.Owned()) a.PreRegisterOwned(REF_MakeDynamic(m.get()));
        Transfer(a,stage,m,d);
        RRef owner{};
        std::unique_ptr<AiSkirmishBase> base;
        std::unique_ptr<EventManager> event;
        std::unique_ptr<Defense> point;
        if (i&1) {
            event=std::make_unique<EventManager>();
            event->mBrain=&brain;
            event->mPeriod=107+i;
        }
        if (i&2) point=std::make_unique<Defense>(d.Position<Vector3>(22));
        TransferOwned(a,base);
        TransferOwned(a,event);
        TransferOwned(a,point);
        TransferUnowned(a,m->mArchetype);
        SER_WriteShared(a,m->mTeamOwner,&owner);
        Intel scout{};
        d.Points().FillIntel(scout,21);
        Field(a,scout);
        Field(a,m->mTargetPreference);
        Field(a,m->mScoutPoints);
        Field(a,m->mAttackTargets);
    }
    void Read(FILE* f,U i) {
        Plan d{i};
        std::unique_ptr<Manager> m;
        CTaskStage stage;
        if (!d.Owned()) {
            m=std::make_unique<Manager>();
            m->mBases.emplace("keep",nullptr);
            m->mLeaderTicks=101;
            m->mThreatTicks=102;
            m->mTargetPreference=ESKIRMISHTARGPREF_Weakest;
            m->mNeedRadar=false;
        }
        std::shared_ptr<Team> alias;
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            for (auto ref:{REF_MakeDynamic(&stage),REF_MakeDynamic(&brain),REF_MakeDynamic(&bp)}) a.PreRegister(ref);
            if (!d.Owned()) a.PreRegister(REF_MakeDynamic(m.get()));
            Transfer(a,stage,m,d);
            RRef owner{};
            std::unique_ptr<AiSkirmishBase> base;
            std::unique_ptr<EventManager> event;
            std::unique_ptr<Defense> point;
            decltype(m->mArchetype) plan=nullptr;
            TransferOwned(a,base);
            TransferOwned(a,event);
            TransferOwned(a,point);
            TransferUnowned(a,plan);
            Require(!base && bool(event)==bool(i&1) && bool(point)==bool(i&2));
            Require(plan==m->mArchetype);
            if (event) Require(event->mPeriod==107+i && event->mBrain==&brain);
            if (point) d.CheckPos(point->mPosition,22);
            SER_ReadShared(a,alias,&owner);
            Intel scout{};
            ESkirmishTargPref target{};
            std::vector<Intel> intel;
            std::vector<Eval> attacks;
            Field(a,scout);
            Field(a,target);
            Field(a,intel);
            Field(a,attacks);
            d.Points().CheckIntel(scout,21);
            Require(target==int(d.Flag(2)) && intel.size()==m->mScoutPoints.size() && attacks.size()==m->mAttackTargets.size());
            for (U j=0;j<intel.size();++j) d.Points().CheckIntel(intel[j],j);
            for (U j=0;j<attacks.size();++j) d.Points().Check(attacks[j],j);
        }
        Verify(*m,stage,d,alias);
        auto* thread=m->mThread;
        auto* events=m->mEvents ? m->mEvents->mThread:nullptr;
        m.reset();
        Require(!thread->mTaskTop && (!events || !events->mTaskTop));
        std::shared_ptr<Team> temporary;
        auto* ptr=alias.get();
        auto count=alias.use_count();
        alias.swap(temporary);
        Require(!alias && temporary.get()==ptr && temporary.use_count()==count);
        temporary.swap(temporary);
        temporary.swap(alias);
        Require(alias.get()==ptr && alias.use_count()==count);
        if (alias) Require(alias->mLeader==i+12);
    }
};
} // namespace strategyser

int main(int argc,char** argv) {
    try { return simarmy::Cases<strategyser::Native>(argc>1 ? std::atoi(argv[1]):512,"strategyser64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"strategyser %s\n",e.what()); return 2; }
}
