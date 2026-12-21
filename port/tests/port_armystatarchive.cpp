#include "sti_unit_constant.h"
#include "blueprint_types.h"
#include "armystatarchive_fixture.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/StatsRType.h"
#include "../src/moho/ArmyTriggers.h"
#include "../src/moho/CAiBrain.h"
#include "gpg/RFastVectorType.h"
#include "gpg/RSharedPointerType.h"

namespace armyarchive {
using namespace Moho;
using namespace gpg;
using Tree=Stats<CArmyStatItem>;
using Stack=managed_fastvector<SCondition>;
using BMap=decltype(CArmyStatItem::mByBlueprint);
using Triggers=std::list<std::shared_ptr<STrigger>>;
struct Native : unit64::Setup {
    unit64::AttributesSetup attrs{*this};
    CAiBrain owner;
    RType *stats,*base,*trigger,*condition,*seq,*byBlueprint,*cache,*list,*shared,*item,*ptr;

    Native() {
        ARMY_STATS_RegisterReflection();
        ARMY_STATS_RegisterReflection();
        SER_RunHelpers();
        condition=bptest::Describe<SCondition>();
        seq=bptest::Describe<Stack>();
        trigger=bptest::Describe<STrigger>();
        shared=bptest::Describe<std::shared_ptr<STrigger>>();
        item=bptest::Describe<CArmyStatItem>();
        byBlueprint=bptest::Describe<BMap>();
        base=bptest::Describe<Tree>();
        cache=bptest::Describe<std::map<std::string,CArmyStatItem*>>();
        ptr=bptest::Describe<CArmyStatItem*>();
        list=bptest::Describe<Triggers>();
        stats=bptest::Describe<CArmyStats>();
        Check(stats->mSerLoadConstruct && stats->mSerSaveConstructArgs && base->mSerLoadConstruct);
        Lifetimes<STrigger>(trigger);
        Lifetimes<CArmyStatItem>(item);
        Pointer();
        Resize();
    }
    template<class T> void Lifetimes(RType* t) {
        auto place=reinterpret_cast<RRef*(*)(RRef*,void*)>(t->mFuncs[3]);
        auto destroy=reinterpret_cast<void(*)(void*)>(t->mFuncs[5]);
        RRef ref;
        alignas(T) unsigned char storage[sizeof(T)];
        Check(place(&ref,nullptr)==&ref && ref.mType==t && !ref.mObj);
        Check(place(&ref,storage)==&ref && ref.mType==t && ref.mObj==storage);
        std::printf("(%s)",static_cast<T*>(ref.mObj)->mName.c_str());
        destroy(storage);
        ref=t->NewRef();
        Check(ref.mType==t && ref.mObj);
        std::printf("(%s)\n",static_cast<T*>(ref.mObj)->mName.c_str());
        ref.Delete();
        reinterpret_cast<void(*)(void*)>(t->mFuncs[2])(nullptr);
    }
    void Pointer() {
        CArmyStatItem sample("Item");
        for (bool valid:{false,true}) {
            CArmyStatItem* target=valid ? &sample:nullptr;
            auto* idx=ptr->IsPointer();
            auto ref=RPointerType<CArmyStatItem>::MakeRef(&target);
            Check(idx==ptr->IsIndexed() && ptr->mUnk60 && idx->GetCount(&target)==int(valid));
            Check(RPointerType<CArmyStatItem>::FromRef(ref)==&target);
            auto child=idx->SubscriptIndex(&target,0);
            Check(child.mObj==target && child.mType==item);
            ShowPointer(ptr->GetLexical(ref),"CArmyStatItem",target);
            TrackedPointerInfo info;
            info.mObj=target;
            info.mType=item;
            CArmyStatItem* result=nullptr;
            idx->AssignPointer(&result,&info);
            Check(result==target);
            auto slot=ptr->NewRef();
            slot.Delete();
            auto copy=reinterpret_cast<RRef*(*)(RRef*,RRef*)>(ptr->mFuncs[1]);
            auto place=reinterpret_cast<RRef*(*)(RRef*,void*)>(ptr->mFuncs[3]);
            auto clone=reinterpret_cast<RRef*(*)(RRef*,void*,RRef*)>(ptr->mFuncs[4]);
            Check(copy(&slot,&ref)==&slot && *static_cast<CArmyStatItem**>(slot.mObj)==target);
            slot.Delete();
            result=&sample;
            Check(place(&slot,&result)==&slot && result==&sample);
            Check(clone(&slot,&result,&ref)==&slot && result==target);
            Check(clone(&slot,nullptr,&ref)==&slot && !slot.mObj && slot.mType==ptr);

            auto sp=valid ? std::make_shared<STrigger>():nullptr;
            idx=shared->IsPointer();
            Check(idx==shared->IsIndexed() && idx->GetCount(&sp)==int(valid));
            child=idx->SubscriptIndex(&sp,17);
            Check(child.mObj==sp.get() && child.mType==trigger);
            ShowPointer(shared->GetLexical({&sp,shared}),"STrigger",sp.get());
        }
    }
    void Resize() {
        STrigger t;
        auto* idx=seq->IsIndexed();
        auto* v=static_cast<Stack*>(&t.mConditions);
        for (U n:{1,2,7,1,9,3,2,0}) {
            idx->SetCount(v,n);
            Check(idx->GetCount(v)==int(n));
            bptest::Lexical(seq,v);
            for (U j=0;j<n;++j) {
                auto r=idx->SubscriptIndex(v,j);
                Check(r.mObj==v->data()+j && r.mType==condition);
                auto& c=(*v)[j];
                Check(!c.mItem && !c.mValue && !c.mOperator);
                c.mCategory.mSet.Add(7);
                c.mCategory.mSet.Add(171);
            }
            Show(U(v->capacity()));
        }
        std::puts("");
        STrigger src;
        auto& other=src.mConditions;
        other.resize(3);
        for (U k=0;k<3;++k) {
            other[k].mCategory.mSet.Add(k);
            other[k].mCategory.mSet.Add(k+171);
            other[k].mValue=float(k+1);
        }
        v->InsertRange(v->begin(),other.begin(),other.end());
        v->InsertRange(v->begin()+1,other.begin(),other.begin()+1);
        v->InsertRange(v->end()-1,other.begin(),other.end());
        v->EraseRange(v->begin()+1,v->begin()+3);
        (*v)[2]=other[2];
        for (auto& c:*v) {
            const auto& cat=c.mCategory;
            ShowCondition(c.mOperator,c.mValue,cat.mHelper.mRules,cat.mSet.mFirstWord,
                          cat.mSet.mWords.begin(),cat.mSet.mWords.end());
        }
        std::puts("");
    }
    void Fill(CArmyStats& dst,U i) {
        dst.Set(keys[0],int(i*4127));
        dst.Set(keys[1],Value(i,0));
        auto* text=dst.CachedInt(keys[2]);
        text->SetType(STAT_TYPE_STRING);
        text->mString=Label(i);
        text->mPrevString="older";
        dst.AddBlueprintStat(keys[3],&attrs.unit,Value(i,1));
        if (i%2) dst.AddBlueprintStat(keys[3],nullptr,Value(i,2));
        for (U j=0;j<3;++j) {
            dst.EnsureTrigger(labels[j]);
            for (U k=0;k<Count(i,j);++k) {
                EntityCategory cat;
                if (armyarchive::Category(i,k)) cat.mHelper.mRules=&attrs.catalog;
                for (auto n:unitinfo::Ordinals(i,k)) cat.mSet.Add(n);
                dst.AddTriggerCondition(labels[j],keys[k%4],ETriggerOperator((k+i)%4),Value(i,k),cat);
            }
        }
    }
    void SaveAliases(BinaryWriteArchive& a,CArmyStats& src) {
        for (int i=0;i!=3;++i) {
            SerSaveConstructResult result;
            stats->mSerSaveConstructArgs(&a,&src,0,nullptr,&result);
            Check(result.mState==kTrackUnowned && result.mSaveFields);
        }
        CArmyStatItem extra("Extra");
        WriteItem(&a,&extra,nullptr);
        a.WritePointer(REF_MakeDynamic(&extra),kTrackUnowned,nullptr);
        SER_WriteShared(a,src.Triggers().front());
        SER_WriteShared(a,std::shared_ptr<STrigger>{});
        for (int j=0;j!=3;++j) item->mSerSave(&a,&extra,0,nullptr);
    }
    void LoadAliases(BinaryReadArchive& a,CArmyStats& dst) {
        for (int i=0;i!=3;++i) Check(a.ReadPointer(nullptr)->mObj==(Owner(sequence) ? &owner:nullptr));
        std::unique_ptr<CArmyStatItem> extra(ReadItem<CArmyStatItem>(&a,nullptr));
        Check(extra && a.ReadPointer(nullptr)->mObj==extra.get());
        std::shared_ptr<STrigger> ptr;
        SER_ReadShared(a,ptr);
        Check(ptr && ptr==dst.Triggers().front() && !ptr.owner_before(dst.Triggers().front()) &&
              !dst.Triggers().front().owner_before(ptr));
        SER_ReadShared(a,ptr);
        Check(!ptr);
        for (int j=0;j!=3;++j) {
            CArmyStatItem sample;
            item->mSerLoad(&a,&sample,0,nullptr);
            Check(sample.mName=="Extra");
        }
    }
    void Save(FILE* file,U n) {
        for (sequence=0;sequence<n;++sequence) {
            U i=sequence;
            CArmyStats source(Owner(i) ? &owner:nullptr);
            Fill(source,i);
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            attrs.Bind(a);
            a.PreRegisterOwned(REF_MakeDynamic(&owner));
            if (Mode(i)==1 || Mode(i)==3) {
                Tree tree;
                if (Mode(i)==3) tree.GetItem("A")->mValue=123;
                RRef ref=Mode(i)==1 ? REF_MakeDynamic(&source) : REF_MakeDynamic(&tree);
                a.WritePointer(ref,kTrackOwned,nullptr);
                a.WritePointer(ref,kTrackUnowned,nullptr);
            } else if (Mode(i)==2) a.Write(base,static_cast<Tree*>(&source),nullptr);
            else if (Mode(i)==4) {
                Tree tree;
                delete tree.mRoot;
                tree.mRoot=nullptr;
                a.Write(base,&tree,nullptr);
            } else if (Mode(i)==5) stats->mSerSave(&a,&source,0,nullptr);
            else a.Write(stats,&source,nullptr);
            if (!Mode(i)) SaveAliases(a,source);
        }
    }
    void Dump(CArmyStats& src) {
        auto* active=src.Find(keys[3]);
        Check(active && !src.Find("stale"));
        std::map<std::string,CArmyStatItem*> map;
        for (auto* key:keys) map.emplace(key,src.Find(key));
        bptest::Lexical(cache,&map);
        auto copy=active->mByBlueprint;
        bptest::Lexical(byBlueprint,&copy);
        for (auto [key,value]:copy) {
            Check(!key || key==&attrs.unit);
            Show(bool(key));
            Show(floats::Bits(value));
        }
        auto& all=src.Triggers();
        bptest::Lexical(list,const_cast<Triggers*>(&all));
        for (auto& entry:all) {
            std::printf("%s:",entry->mName.c_str());
            U k=0;
            for (auto& c:entry->mConditions) {
                Check(c.mItem==src.Find(keys[k++%4]));
                const auto& cat=c.mCategory;
                Check(!cat.mHelper.mRules || cat.mHelper.mRules==&attrs.catalog);
                ShowCondition(c.mOperator,c.mValue,cat.mHelper.mRules,cat.mSet.mFirstWord,
                              cat.mSet.mWords.begin(),cat.mSet.mWords.end());
            }
        }
        Show(src.Owner()!=nullptr);
    }
    void Load(FILE* file,U n) {
        for (sequence=0;sequence<n;++sequence) {
            U i=sequence;
            CArmyStats dest;
            dest.Set("stale",77);
            dest.EnsureTrigger("old");
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            attrs.Bind(a);
            a.PreRegister(REF_MakeDynamic(&owner));
            if (Mode(i)==1 || Mode(i)==3) {
                auto* info=a.ReadPointer(nullptr);
                Check(info==a.ReadPointer(nullptr) && info->mObj);
                Show(info->mState);
                if (Mode(i)==1) {
                    Check(info->mType==stats);
                    auto* made=static_cast<CArmyStats*>(info->mObj);
                    Check(made->Owner()==(Owner(i) ? &owner:nullptr));
                    Dump(*made);
                } else {
                    Check(info->mType==base);
                    auto& tree=*static_cast<Tree*>(info->mObj);
                    Check(tree.GetItem("A",false)->mValue==123);
                }
            } else if (Mode(i)==2 || Mode(i)==4) {
                a.Read(base,static_cast<Tree*>(&dest),nullptr);
                Check((dest.Root()!=nullptr)==(Mode(i)==2));
                Check(!dest.FindTrigger("old") && dest.Triggers().empty());
                Check(!dest.Find("stale"));
                if (dest.Root()) Show(dest.Find(keys[0])->mValue.load());
            } else {
                if (Mode(i)==5) stats->mSerLoad(&a,&dest,0,nullptr);
                else a.Read(stats,&dest,nullptr);
                Dump(dest);
                if (!Mode(i)) LoadAliases(a,dest);
            }
            std::puts("");
        }
        Show(attrs.catalog.lookups);
    }
};
} // namespace armyarchive

int main(int argc,char** argv) {
    return anires::Run<armyarchive::Native>(argc>1?std::atoi(argv[1]):256,"armystatarchive64.tmp");
}
