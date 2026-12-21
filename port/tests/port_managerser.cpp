#include "managerser_fixture.h"
#include "strategyitem_native.h"
#include "../src/moho/AiManagerArchive.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/Unit.h"

namespace managerser {
using namespace Moho;
using namespace gpg;
using namespace archive_fields;
using Manager=AiSkirmishManager;
using Engineer=AiEngineerSkirmishManager;
using Factory=AiFactorySkirmishManager;
using Form=AiFormSkirmishManager;
struct Native : strategyitem::Data {
    Unit units[5];
    template<class T> static void CheckType() {
        auto* t=bptest::Describe<T>();
        alignas(T) unsigned char storage[sizeof(T)];
        auto construct=reinterpret_cast<RRef*(*)(RRef*,void*)>(t->mFuncs[3]);
        RRef ref{};
        construct(&ref,storage);
        auto& m=*static_cast<T*>(ref.mObj);
        Require(ref.mType==t && ref.mObj==storage && !m.mBrain && !m.mNext && m.mPeriod==50);
        Require(REF_UpcastStatic(ref,RTYPE_Of<CTask>()).mObj==static_cast<CTask*>(&m));
        reinterpret_cast<void(*)(void*)>(t->mFuncs[5])(storage);
    }
    static void Register() {
        STRATEGY_RegisterManagers();
        STRATEGY_RegisterManagers();
        SER_RunHelpers();
        bptest::Describe<Manager>();
        CheckType<Engineer>();
        CheckType<Factory>();
        CheckType<Form>();
    }
    static void Finish() {
        Require(!TaskInstanceCount() && !TaskThreadInstanceCount() && !CAiBrain::InstanceCount());
    }
    static RType* Type(Case d) {
        return d.Kind()==1?RTYPE_Of<Engineer>():(d.Kind()==2?RTYPE_Of<Factory>():RTYPE_Of<Form>());
    }
    static RType* ItemType(Case d) {
        return d.Kind()==1?RTYPE_Of<AiSkirmishEngineerItem>():
            (d.Kind()==2?RTYPE_Of<AiSkirmishFactoryItem>():RTYPE_Of<AiSkirmishFormItem>());
    }
    std::unique_ptr<Manager> Setup(Case d,bool read) {
        if (read && d.Owned()) return {};
        auto ref=Type(d)->NewRef();
        std::unique_ptr<Manager> out(static_cast<Manager*>(REF_UpcastStatic(ref,RTYPE_Of<Manager>()).mObj));
        auto& m=*out;
        if (read) {
            if (d.Prefix()) {
                m.mOwnedItems.push_back(std::make_unique<AiSkirmishEngineerItem>());
                m.mItems.push_back(m.mOwnedItems.back().get());
            }
            m.mBaseName="overwritten long manager name";
            return out;
        }
        m.mBrain=d.Brain()?&brain:nullptr;
        m.mEnabled=d.Enabled();
        m.mSort=d.Sort();
        m.mUnknown2e=d.Extra();
        m.mPeriod=d.Period();
        m.mNext=d.Next();
        m.mBaseName=d.Base();
        for (U n=0;n<d.Count();++n) {
            AiSkirmishItem* item=nullptr;
            if (!d.IsNull(n)) {
                auto made=REF_UpcastStatic(ItemType(d)->NewRef(),RTYPE_Of<AiSkirmishItem>());
                item=static_cast<AiSkirmishItem*>(made.mObj);
                m.mOwnedItems.emplace_back(item);
                Fill(*item,d.Plan(n));
            }
            m.mItems.push_back(item);
        }
        if (auto* form=dynamic_cast<Form*>(&m)) {
            form->mUnknown54=d.Form(0);
            form->mUnknown58={d.Form(1),d.Form(2),d.Form(3)};
        } else {
            if (auto* engineer=dynamic_cast<Engineer*>(&m)) engineer->mCount=d.Engineers();
            auto& members=m.mUnits.mMembers;
            members.resize(d.Units(),nullptr);
            for (U i=0;i<d.Units();++i) members[i]=&units[i%5];
        }
        return out;
    }
    void CheckManager(Manager& m,Case d) {
        Require(REF_MakeDynamic(&m).mType==Type(d) && m.mBrain==(d.Brain()?&brain:nullptr));
        Require(m.mEnabled==d.Enabled() && m.mSort==d.Sort() && m.mUnknown2e==d.Extra());
        Require(m.mPeriod==d.Period() && m.mNext==d.Next() && m.mBaseName==d.Base());
        Require(m.mItems.size()==d.Count()+d.Prefix());
        U owned=d.Prefix();
        if (owned) Require(m.mItems.front()==m.mOwnedItems.front().get());
        for (U n=0;n<d.Count();++n) {
            auto* item=m.mItems[n+d.Prefix()];
            if (d.IsNull(n)) Require(!item);
            else {
                Require(item && REF_MakeDynamic(item).mType==ItemType(d));
                Require(owned<m.mOwnedItems.size() && m.mOwnedItems[owned++].get()==item);
                Check(*item,d.Plan(n));
            }
        }
        Require(owned==m.mOwnedItems.size());
        if (d.BaseOnly()) return;
        if (auto* form=dynamic_cast<Form*>(&m)) {
            auto& v=form->mUnknown58;
            Require(form->mUnknown54==d.Form(0) && v.x==d.Form(1) && v.y==d.Form(2) && v.z==d.Form(3));
        } else {
            if (auto* engineer=dynamic_cast<Engineer*>(&m)) Require(engineer->mCount==d.Engineers());
            auto& members=m.mUnits.mMembers;
            Require(members.size()==d.Units());
            for (U i=0;i<d.Units();++i) Require(members[i]==&units[i%5]);
        }
    }
    template<class A> void Transfer(A& a,std::unique_ptr<Manager>& m,Case d) {
        constexpr bool read=std::is_same_v<A,BinaryReadArchive>;
        spec.Bind(a);
        auto bind=[&](auto* p) {
            if constexpr (read) a.PreRegister(REF_MakeDynamic(p));
            else a.PreRegisterOwned(REF_MakeDynamic(p));
        };
        bind(&brain);
        for (auto& u:units) bind(&u);
        if (d.Owned()) {
            std::vector<AiSkirmishItem*> aliases;
            if (!read) aliases=m->mItems;
            if (!d.Mode()) Field(a,aliases);
            TransferOwned(a,m);
            if (d.Mode()) Field(a,aliases);
            Require(aliases==m->mItems);
        } else {
            auto* type=d.BaseOnly()?RTYPE_Of<Manager>():Type(d);
            if (d.Mode()==2 || (d.BaseOnly() && (d.i/24)%5==0)) {
                RRef owner{};
                if constexpr (read) a.Read(type,m.get(),&owner);
                else a.Write(type,m.get(),&owner);
            } else if constexpr (read) type->mSerLoad(&a,m.get(),1,nullptr);
            else type->mSerSave(&a,m.get(),1,nullptr);
        }
    }
    void Write(FILE* f,U i) {
        auto job=Setup({i},false);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Transfer(a,job,{i});
    }
    void Read(FILE* f,U i) {
        auto job=Setup({i},true);
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,job,{i});
        }
        CheckManager(*job,{i});
    }
};
} // namespace managerser

int main(int argc,char** argv) {
    try { return simarmy::Cases<managerser::Native>(argc>1?std::atoi(argv[1]):512,"managerser64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"managerser %s\n",e.what()); return 2; }
}