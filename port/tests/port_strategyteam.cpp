#include "strategyteam_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/AiTeamArchive.h"
#include "../src/moho/AiSkirmishEvent.h"
#include "../src/moho/ArchiveFields.h"
#include "gpg/RSharedPointerType.h"

namespace strategyteam {
using namespace Moho;
using namespace gpg;
using archive_fields::Field;
using Team=AiSkirmishTeamManager;
using Alert=Team::Alert;
using Pick=Team::Target;
using Alerts=std::vector<Alert>;
using Picks=std::vector<Pick>;
using Armies=std::vector<unsigned>;

template<class T> T& At(std::vector<T>& v,U i) {
    auto r=RTYPE_Of<std::vector<T>>()->IsIndexed()->SubscriptIndex(&v,i);
    Require(r.mObj==&v[i] && r.mType==RTYPE_Of<T>());
    return v[i];
}
struct Native {
    static void Register() {
        STRATEGY_RegisterTeams();
        STRATEGY_RegisterTeams();
        SER_RunHelpers();
        bptest::Describe<Armies>();
        bptest::Describe<Pick>();
        bptest::Describe<Alert>();
        bptest::Describe<Picks>();
        bptest::Describe<Alerts>();
        bptest::Describe<Team>();
        auto* type=RTYPE_Of<Team>();
        auto object=type->NewRef();
        Require(object.mType==type && static_cast<Team*>(object.mObj)->mTarget==~0u);
        object.Delete();
        alignas(Team) unsigned char buffer[sizeof(Team)];
        RRef r{};
        reinterpret_cast<RRef*(*)(RRef*,void*)>(type->mFuncs[3])(&r,buffer);
        Require(r.mObj==buffer && r.mType==type && static_cast<Team*>(r.mObj)->mLeader==~0u);
        reinterpret_cast<void(*)(void*)>(type->mFuncs[5])(buffer);
    }
    static void Finish() {}
    static void Fill(Team& team,Sample d) {
        RTYPE_Of<Armies>()->IsIndexed()->SetCount(&team.mArmies,d.Members());
        for (U j=0;j<d.Members();++j) At(team.mArmies,j)=d.Member(j);
        team.mLeader=d.Leader();
        team.mTarget=d.Target();
        auto* picks=RTYPE_Of<Picks>()->IsIndexed();
        picks->SetCount(&team.mTargets,d.Targets()+3);
        picks->SetCount(&team.mTargets,d.Targets());
        for (U j=0;j<d.Targets();++j) At(team.mTargets,j)={nullptr,std::int16_t(j),1.f,2.f};
        auto* alerts=RTYPE_Of<Alerts>()->IsIndexed();
        alerts->SetCount(&team.mAlerts,d.Alerts()+4);
        alerts->SetCount(&team.mAlerts,d.Alerts());
        for (U j=0;j<d.Alerts();++j) At(team.mAlerts,j)=d.Alert<Alert>(j);
    }
    static void Check(Team& team,Sample d,U transient) {
        Require(RTYPE_Of<Armies>()->IsIndexed()->GetCount(&team.mArmies)==int(d.Members()));
        for (U j=0;j<d.Members();++j) Require(At(team.mArmies,j)==d.Member(j));
        Require(team.mLeader==d.Leader() && team.mTarget==d.Target());
        Require(RTYPE_Of<Picks>()->IsIndexed()->GetCount(&team.mTargets)==int(transient));
        for (U j=0;j<transient;++j) {
            auto& p=At(team.mTargets,j);
            Require(p.threat==std::int16_t(j) && p.score==2.f);
        }
        Require(RTYPE_Of<Alerts>()->IsIndexed()->GetCount(&team.mAlerts)==int(d.Alerts()));
        for (U j=0;j<d.Alerts();++j) d.Check(At(team.mAlerts,j),j);
    }
    void Write(FILE* f,U i) {
        Sample d{i};
        auto team=std::make_shared<Team>();
        Fill(*team,d);
        auto extra=d.Alert<Alert>(43);
        auto air=ESkirmishDistressType(extra.air);
        Picks scratch;
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        auto start=std::ftell(f);
        RTYPE_Of<Team>()->mSerSave(&a,team.get(),0,nullptr);
        RTYPE_Of<Alert>()->mSerSave(&a,&extra,0,nullptr);
        Require(std::ftell(f)==start);
        if (i&1) RTYPE_Of<Team>()->mSerSave(&a,team.get(),1,nullptr);
        else Field(a,*team);
        SER_WriteShared(a,team);
        SER_WriteShared(a,team);
        SER_WriteShared(a,std::shared_ptr<Team>{});
        Field(a,team->mArmies);
        Field(a,team->mAlerts);
        Field(a,air);
        if (i&1) RTYPE_Of<Alert>()->mSerSave(&a,&extra,1,nullptr);
        else Field(a,extra);
        Field(a,scratch);
        Require(!a.mResets);
    }
    void Read(FILE* f,U i) {
        Sample d{i},old{i+13};
        Team t;
        Fill(t,old);
        Alert extra=old.Alert<Alert>(61);
        Armies indices;
        Alerts warnings;
        Picks scratch(4);
        std::shared_ptr<Team> one,two,empty=std::make_shared<Team>();
        ESkirmishDistressType air{};
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            auto start=std::ftell(f);
            RTYPE_Of<Team>()->mSerLoad(&a,&t,0,nullptr);
            RTYPE_Of<Alert>()->mSerLoad(&a,&extra,0,nullptr);
            Require(std::ftell(f)==start);
            Check(t,old,old.Targets());
            old.Check(extra,61);
            if (i&1) RTYPE_Of<Team>()->mSerLoad(&a,&t,1,nullptr);
            else Field(a,t);
            SER_ReadShared(a,one);
            SER_ReadShared(a,two);
            SER_ReadShared(a,empty);
            Field(a,indices);
            Field(a,warnings);
            Field(a,air);
            if (i&1) RTYPE_Of<Alert>()->mSerLoad(&a,&extra,1,nullptr);
            else Field(a,extra);
            Field(a,scratch);
            Require(scratch.empty());
        }
        Require(one && one==two && one.use_count()==2 && !empty);
        Check(t,d,old.Targets());
        Check(*two,d,0);
        std::weak_ptr<Team> probe=one;
        one.reset();
        Check(*two,d,0);
        two.reset();
        Require(probe.expired());
        d.Check(extra,43);
        Require(U(air)==extra.air && indices.size()==d.Members() && warnings.size()==d.Alerts());
        for (U j=0;j<d.Members();++j) Require(indices[j]==d.Member(j));
        for (U j=0;j<d.Alerts();++j) d.Check(warnings[j],j);
        bptest::Lexical(RTYPE_Of<Armies>(),&indices);
        bptest::Lexical(RTYPE_Of<Alerts>(),&warnings);
        bptest::Lexical(RTYPE_Of<Picks>(),&t.mTargets);
        t.mTargets.clear();
        t.mAlerts.clear();
        Require(t.mTargets.empty() && t.mAlerts.empty());
    }
};
} // namespace strategyteam
int main(int argc,char** argv) {
    try { return simarmy::Cases<strategyteam::Native>(argc>1 ? std::atoi(argv[1]):512,"strategyteam64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"strategyteam %s\n",e.what()); return 2; }
}
