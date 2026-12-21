#include "sti_unit_constant.h"
#include "../src/moho/StatReflect.h"
#include "gpg/RSharedPointerType.h"

namespace unitconstant {
using namespace unit64;
using Tree=Stats<StatItem>;
using Constant=SSTIUnitConstantData;

struct Native : Setup {
    AttributesSetup attrs{*this};
    gpg::RType* data=attrs.CheckType<Constant>();
    std::shared_ptr<Tree> trees[4]{};
    Native() {
        for (U i=1;i<4;++i) {
            auto& t=trees[i];
            struct Storage { Tree tree; };
            auto holder=std::make_shared<Storage>();
            t=std::shared_ptr<Tree>(holder,&holder->tree);
            SetStatValue(*t->GetItem("Unit/Test"),ExpectedValue(i));
        }
    }
    void Save(FILE* f,U n) {
        gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Bind(a);
        attrs.Bind(a);
        Attributes v;
        CheckDefaults(v.mValues);
        Check(!v.mBlueprint && !v.mCategory.mHelper.mRules && v.mCategory.empty());
        Check(!v.mUnknownA4 && !v.mCommandCaps && !v.mToggleCaps && !v.mFireState);
        Check(v.mUnknownB4 && v.mUnknownB5 && v.mUnknownB6);
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            attrs.Fill(v,i);
            Attributes copy(v);
            attrs.Verify(copy,i);
            Check(v.mCategory.mSet.mWords.begin()!=copy.mCategory.mSet.mWords.begin());
            Input s(i);
            Constant c{s.flags[0],trees[StatsId(i)],s.flags[1],s.constant,s.flags[2]};
            if (i%5==1 || i%5==2) {
                attrs.attr->mSerSave(&a,&v,0,nullptr);
                data->mSerSave(&a,&c,1,nullptr);
            } else {
                a.Write(attrs.attr,&v,nullptr);
                a.Write(data,&c,nullptr);
            }
            a.WritePointer(gpg::REF_MakeDynamic(v.mBlueprint),gpg::kTrackUnowned,nullptr);
            gpg::SER_WriteShared(a,c.mStats);
            a.Write(gpg::RTYPE_Of<ERuleBPUnitCommandCaps>(),&v.mCommandCaps,nullptr);
            a.Write(gpg::RTYPE_Of<ERuleBPUnitToggleCaps>(),&v.mToggleCaps,nullptr);
            a.Write(gpg::RTYPE_Of<EFireState>(),&v.mFireState,nullptr);
        }
    }
    void Read(gpg::BinaryReadArchive& a,U n,std::weak_ptr<Tree>* refs) {
        Bind(a);
        attrs.Bind(a);
        Constant c;
        std::shared_ptr<Tree> extra;
        Attributes v;
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            if (i%5==1 || i%5==2) {
                attrs.attr->mSerLoad(&a,&v,0,nullptr);
                data->mSerLoad(&a,&c,1,nullptr);
            } else {
                a.Read(attrs.attr,&v,nullptr);
                a.Read(data,&c,nullptr);
            }
            attrs.Verify(v,i);
            unitconstant::Verify(i,c.mValues,c.mUnknown00,c.mUnknown0C,c.mUnknown1C);
            U j=StatsId(i);
            Check(bool(c.mStats)==bool(j));
            if (j) {
                if (refs[j].expired()) refs[j]=c.mStats;
                Check(refs[j].lock()==c.mStats && c.mStats!=trees[j]);
                auto* item=c.mStats->GetItem("Unit/Test",false);
                Check(item && item->mValue==ExpectedValue(j));
            }
            auto* bp=a.ReadPointer(nullptr);
            gpg::SER_ReadShared(a,extra);
            Check(bp->mObj==v.mBlueprint && c.mStats==extra);
            Check(!c.mStats.owner_before(extra) && !extra.owner_before(c.mStats));
            if (c.mStats) {
                auto owners=c.mStats.use_count();
                {
                    Constant other=c;
                    Check(other.mStats==c.mStats && c.mStats.use_count()==owners+1);
                    std::swap(other.mStats,extra);
                    extra.reset();
                }
                Check(c.mStats.use_count()==owners-1);
            }
            ERuleBPUnitCommandCaps command{};
            ERuleBPUnitToggleCaps toggle{};
            EFireState fire{};
            a.Read(gpg::RTYPE_Of<ERuleBPUnitCommandCaps>(),&command,nullptr);
            a.Read(gpg::RTYPE_Of<ERuleBPUnitToggleCaps>(),&toggle,nullptr);
            a.Read(gpg::RTYPE_Of<EFireState>(),&fire,nullptr);
            Check(command==v.mCommandCaps && toggle==v.mToggleCaps && fire==v.mFireState);
        }
    }
    void Load(FILE* f,U n) {
        std::weak_ptr<Tree> refs[4]{};
        {
            gpg::BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Read(a,n,refs);
            if (n>=4) Check(!refs[1].expired());
        }
        for (auto& r:refs) Check(r.expired());
        Check(attrs.catalog.lookups==int(n>=2));
    }
};
} // namespace unitconstant

int main(int argc,char** argv) {
    return anires::Run<unitconstant::Native>(argc>1 ? std::atoi(argv[1]) : 256,"stiunitconstant64.tmp");
}
