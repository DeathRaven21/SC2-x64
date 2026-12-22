#include "strategydefense_fixture.h"
#include "pointer_slot.h"
#include "../src/moho/AiDefenseArchive.h"
#include "../src/moho/ArchiveFields.h"

namespace strategydefense {
using namespace Moho;
using namespace gpg;
using namespace archive_fields;
using Defense=AiSkirmishDefensivePoint;
using Data=SkirmishPositionIndex;
using Queries=std::vector<Data>;
using Links=std::vector<Defense*>;

struct Native {
    static void Register() {
        STRATEGY_RegisterDefenses();
        STRATEGY_RegisterDefenses();
        SER_RunHelpers();
        bptest::Describe<Data>();
        bptest::Describe<Queries>();
        bptest::Describe<Defense>();
        bptest::Describe<Defense*>();
        bptest::Describe<Links>();
        Data slot{};
        for (auto* p:{static_cast<Data*>(nullptr),&slot}) {
            auto ref=REF_MakeDynamic(p);
            Require(ref.mObj==p && ref.mType==RTYPE_Of<Data>());
        }
        Queries values{{1,2,3}};
        try { RTYPE_Of<Queries>()->IsIndexed()->SetCount(&values,0xffffffffu/12+1);Require(false); }
        catch (const std::length_error&) {}
        Require(values.size()==1 && values[0].index==3);
        Defense records[3];
        bptest::TestPointerSlot(RTYPE_Of<Defense*>(),records);
    }
    static void Finish() {}
    static void Fill(Defense& p,Sample d) {
        p.mDefenses=d.Counts();
        p.mOccupied=d.Occupied();
        p.mPosition=d.Position<Vector3>();
        auto* index=RTYPE_Of<Queries>()->IsIndexed();
        index->SetCount(&p.mPositionSlots,d.Count()+3);
        index->SetCount(&p.mPositionSlots,d.Count());
        for (U j=0;j<d.Count();++j) p.mPositionSlots[j]=d.Slot<Data>(j);
    }
    static void Check(Defense& p,Sample d) {
        auto ref=p.GetDerivedObjectRef();
        Require(ref.mObj==&p && ref.mType==RTYPE_Of<Defense>());
        auto pos=d.Position<Vector3>();
        Require(p.mPosition.x==pos.x && p.mPosition.y==pos.y && p.mPosition.z==pos.z);
        Require(p.mOccupied==d.Occupied() && p.mDefenses==d.Counts());
        for (auto& pair:p.mDefenses) Require(p.Count(pair.first)==pair.second);
        Require(!p.Count("missing"));
        bptest::Lexical(RTYPE_Of<strategymaps::Counts>(),&p.mDefenses);
        auto* index=RTYPE_Of<Queries>()->IsIndexed();
        Require(index->GetCount(&p.mPositionSlots)==int(d.Count()));
        for (U j=0;j<d.Count();++j) {
            auto value=index->SubscriptIndex(&p.mPositionSlots,j);
            Require(value.mObj==&p.mPositionSlots[j] && value.mType==RTYPE_Of<Data>());
            d.CheckSlot(p.mPositionSlots[j],j);
        }
        bptest::Lexical(RTYPE_Of<Queries>(),&p.mPositionSlots);
    }
    void Write(FILE* file,U i) {
        Sample d{i};
        Defense first;
        auto second=std::make_unique<Defense>();
        Fill(first,d);
        Fill(*second,{i+17});
        Defense* p[]{nullptr,&first,second.get()};
        Links list(d.Links()+4);
        RTYPE_Of<Links>()->IsIndexed()->SetCount(&list,d.Links());
        for (U j=0;j<d.Links();++j) list[j]=p[d.Pick(j)];
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegisterOwned(REF_MakeDynamic(&first));
        if (i%3==0) Field(a,first);
        else first.GetClass()->mSerSave(&a,&first,0,nullptr);
        if (i&2) Field(a,list);
        TransferOwned(a,second);
        if (!(i&2)) Field(a,list);
        TransferUnowned(a,p[d.Pick(4)]);
        auto extra=d.Slot<Data>(51);
        if (i%3==2) RTYPE_Of<Data>()->mSerSave(&a,&extra,0,nullptr);
        else Field(a,extra);
        Field(a,first.mPositionSlots);
        Require(!a.mResets);
    }
    void Read(FILE* file,U i) {
        Sample d{i};
        Defense first;
        Fill(first,{i+2});
        Links list(6);
        std::unique_ptr<Defense> second;
        Defense* link=nullptr;
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            a.PreRegister(REF_MakeDynamic(&first));
            if (i%3==0) Field(a,first);
            else first.GetClass()->mSerLoad(&a,&first,0,nullptr);
            if (i&2) Field(a,list);
            TransferOwned(a,second);
            if (!(i&2)) Field(a,list);
            TransferUnowned(a,link);
            Data extra{};
            if (i%3==2) RTYPE_Of<Data>()->mSerLoad(&a,&extra,0,nullptr);
            else Field(a,extra);
            d.CheckSlot(extra,51);
            Queries copy;
            Field(a,copy);
            Require(copy.size()==d.Count());
            for (U j=0;j<d.Count();++j) d.CheckSlot(copy[j],j);
        }
        Require(second!=nullptr);
        Check(first,d);
        Check(*second,{i+17});
        Defense* p[]{nullptr,&first,second.get()};
        for (auto* item:p) {
            auto ref=REF_MakeDynamic(item);
            Require(ref.mObj==item && ref.mType==RTYPE_Of<Defense>());
        }
        Require(link==p[d.Pick(4)]);
        auto* index=RTYPE_Of<Links>()->IsIndexed();
        Require(index->GetCount(&list)==int(d.Links()));
        for (U j=0;j<d.Links();++j) {
            auto r=index->SubscriptIndex(&list,j);
            Require(list[j]==p[d.Pick(j)] && r.mType==RTYPE_Of<Defense*>() && r.mObj==&list[j]);
        }
        bptest::Lexical(RTYPE_Of<Links>(),&list);
    }
};
} // namespace strategydefense
int main(int argc,char** argv) {
    try { return simarmy::Cases<strategydefense::Native>(argc>1 ? std::atoi(argv[1]):512,"strategydefense64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"strategydefense %s\n",e.what()); return 2; }
}
