#include "../src/moho/EntitySet.h"
#include "../src/moho/Unit.h"
#include "../src/moho/ReconBlip.h"
#include "blueprint_types.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}
#include "entityset_fixture.h"

namespace entityset {
using namespace Moho;
using namespace gpg;
using Array=std::vector<UnitSet>;
static RType *pointer,*inner,*outer,*setTypes[types];
struct Native {
    ScriptState vm;
    Unit actors[units];
    Entity plain;
    EntitySetBase base;
    EntitySet entities;
    WeakEntitySet weak;
    UnitSet members;
    WeakUnitSet weakUnits;
    Array entries;
    EntitySetBase* sets[types]{&base,&entities,&weak,&members,&weakUnits};

    static void Init() {
        ENTITYSET_RegisterReflection();
        SER_RunHelpers();
        pointer=bptest::Describe<Entity*>();
        inner=bptest::Describe<fastvector<Entity*>>();
        setTypes[0]=bptest::Describe<EntitySetBase>();
        setTypes[1]=bptest::Describe<EntitySet>();
        setTypes[2]=bptest::Describe<WeakEntitySet>();
        setTypes[3]=bptest::Describe<UnitSet>();
        setTypes[4]=bptest::Describe<WeakUnitSet>();
        outer=bptest::Describe<Array>();
        Entity* slot=nullptr;
        auto ref=REF_Make(&slot);
        Check(ref.mType==pointer && pointer->GetLexical(ref)=="NULL");
        using Copy=RRef*(*)(RRef*,RRef*);
        using Construct=RRef*(*)(RRef*,void*);
        using CopyPlace=RRef*(*)(RRef*,void*,RRef*);
        RRef copy{};
        alignas(Entity*) unsigned char storage[sizeof(Entity*)]{};
        reinterpret_cast<Construct>(pointer->mFuncs[3])(&copy,storage);
        Check(copy.mObj==storage && copy.mType==pointer);
        reinterpret_cast<CopyPlace>(pointer->mFuncs[4])(&copy,storage,&ref);
        Check(copy.mObj==storage && !*static_cast<Entity**>(copy.mObj));
        reinterpret_cast<Copy>(pointer->mFuncs[1])(&copy,&ref);
        Check(copy.mType==pointer && !*static_cast<Entity**>(copy.mObj));
        copy.Delete();
        pointer->NewRef().Delete();
        DListNode head;
        UnitSet a,b;
        a.Link().MoveToTailOf(&head);
        b.Link().MoveToTailOf(&head);
        a.mMembers.resize(7,nullptr);
        b=a;
        UnitSet c(b);
        Check(c.Link().Empty() && head.mNext==&a.Link() && head.mPrev==&b.Link());
        Check(a.mMembers.begin()!=b.mMembers.begin() && b.mMembers.begin()!=c.mMembers.begin());
    }
    static void Finish() {}
    U Count() { return types+outer->IsIndexed()->GetCount(&entries); }
    EntitySetBase& At(U i) {
        if (i<types) return *sets[i];
        auto ref=outer->IsIndexed()->SubscriptIndex(&entries,i-types);
        Check(ref.mObj==&entries[i-types] && ref.mType==setTypes[3]);
        return entries[i-types];
    }
    void Resize(U n) { outer->IsIndexed()->SetCount(&entries,n); }
    Entity* Address(U index) {
        return index<units ? static_cast<Entity*>(&actors[index]):index==units ? nullptr:&plain;
    }
    void SetCount(U i,U n) { inner->IsIndexed()->SetCount(&At(i).mMembers,n); }
    void Set(U i,U j,U v) { At(i).mMembers[j]=Address(v); }
    void CopySets() {
        Array all(entries),half(all.begin(),all.begin()+all.size()/2),empty,assigned;
        Check(all.size()==entries.size() && all.capacity()==all.size());
        for (auto* source:{&half,&all,&half,&all,&empty,&all}) {
            assigned=*source;
            Show(U(assigned.size()));Show(U(assigned.capacity()));
            for (U i=0;i<assigned.size();++i) {
                auto& set=assigned[i];
                auto& list=set.mMembers;
                Check(set.Link().Empty() && list.begin()!=all[i].mMembers.begin());
                Show(U(list.size()));
                for (auto* member:list) {
                    U k=0;
                    while (k<=units+1 && member!=Address(k)) ++k;
                    Check(k<=units+1);Show(k);
                }
            }
        }
        auto* old=all.data();
        all.swap(assigned);
        Check(assigned.data()==old);
        all.swap(assigned);
        Check(all.data()==old);
    }
    void Trace() {
        CopySets();
        bptest::Lexical(outer,&entries);
        for (U i=0;i<Count();++i) {
            auto& set=At(i);
            Check(set.Link().Empty());
            auto& list=set.mMembers;
            bptest::Lexical(inner,&list);
            for (int j=0;j<inner->IsIndexed()->GetCount(&list);++j) {
                auto slot=inner->IsIndexed()->SubscriptIndex(&list,j);
                Check(slot.mObj==&list[j] && slot.mType==pointer);
                U k=0;
                while (k<=units+1 && list[j]!=Address(k)) ++k;
                Check(k<=units+1);
                Show(k);
                Check(pointer->IsPointer()->GetCount(slot.mObj)==int(k!=units));
                auto value=pointer->IsPointer()->SubscriptIndex(slot.mObj,0);
                Check(value.mType==(k<units?RTYPE_Of<Unit>():RTYPE_Of<Entity>()));
                Check(value.mObj==(k<units ? static_cast<void*>(actors+k):Address(k)));
            }
        }
    }
    void PruneAndConvert(U k) {
        actors[0].mConstant.mEntity.value=k*0x4173c35bu;
        actors[1].mConstant.mEntity.value=~k*0x6aa4317bu;
        Show(actors[0].GetId().value);
        Show(EntitySetBase::Before(&actors[0],&actors[1]));
        actors[0].mUnknown1A1=k&1;
        Show(actors[0].IsDestroyed());
        ReconBlip blip;
        if (k%3) blip.mSource.Set(&actors[2]);
        Show(blip.mSource.Get()==&actors[2]);
        auto* L=vm.Get();
        Check(!vm.Run(setup,"@fixture"));
        base.mMembers.resize(units,nullptr);
        for (U i=0;i<units;++i) {
            actors[i].mUnknown1A2=(k>>i)&1;
            lua_getglobal(L,("actor"+std::to_string(i+1)).c_str());
            LuaObject value(L,-1);
            lua_pop(L,1);
            Check(actors[i].CScriptObject::Attach(value));
            base.mMembers[i]=&actors[(i*5+k)%units];
        }
        base.Prune();
        EntitySetBase copy(base),assigned;
        assigned=copy;
        auto other=assigned;
        for (auto* v:{&copy,&assigned,&other}) {
            Check(v->Link().Empty() && v->mMembers.begin()!=base.mMembers.begin());
            Check(v->mMembers.size()==base.mMembers.size() &&
                  std::equal(v->mMembers.begin(),v->mMembers.end(),base.mMembers.begin()));
        }
        int top=lua_gettop(L);
        auto result=base.ToLua(L);
        Check(lua_gettop(L)==top && result.Push());
        lua_setglobal(L,"out");
        Check(!vm.Run(collect,"@fixture"));
        lua_getglobal(L,"result");
        std::printf("%s",lua_tostring(L,-1));
        lua_pop(L,1);
        if (!base.mMembers.empty()) {
            Check(!vm.Run("table.insert=nil","@fixture"));
            try { base.ToLua(L); std::abort(); } catch (const LuaRuntimeError&) {}
            Check(lua_gettop(L)==top);
        }
    }
    void Save(FILE* f) {
        for (U i=0;i<=types;++i) {
            EntitySetBase* target=i<types?sets[i]:nullptr;
            auto ref=REF_MakeDynamic(target);
            Check(ref.mObj==target && ref.mType==setTypes[0]);
        }
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& actor:actors) w.PreRegisterOwned(REF_MakeDynamic(&actor));
        w.PreRegisterOwned(REF_MakeDynamic(&plain));
        for (U i=0;i<types;++i) w.Write(setTypes[i],sets[i],nullptr);
        w.Write(outer,&entries,nullptr);
    }
    void Load(FILE* f) {
        BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& actor:actors) r.PreRegister(REF_MakeDynamic(&actor));
        r.PreRegister(REF_MakeDynamic(&plain));
        for (U i=0;i<types;++i) r.Read(setTypes[i],sets[i],nullptr);
        r.Read(outer,&entries,nullptr);
        Check(r.mPointers.size()==units+1+Count());
        for (U i=0;i<Count();++i) {
            auto& entry=r.mPointers[units+1+i];
            Check(entry.mType==setTypes[0] && entry.mObj==&At(i) && entry.mState==kTrackOwned);
        }
    }
};
} // namespace entityset

int main(int argc,char** argv) {
    return entityset::Cases<entityset::Native>(argc>1?std::atoi(argv[1]):256,"entityset64.tmp");
}
