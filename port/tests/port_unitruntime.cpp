#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/RWeakPtrType.h"
#include "blueprint_types.h"
#include "unitruntime_fixture.h"

namespace runtime {
using namespace Moho;
using namespace gpg;
using UW=WeakPtr<Unit>;
using EW=WeakPtr<Entity>;
static RType *unit,*entity,*uw,*ew;

struct Native {
    Sim sim;
    struct Spec final : ISpec {
        int next=0;
        int NextBlueprintOrdinal() override { return next++; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    RUnitBlueprint bp{"runtime",&spec};
    std::unique_ptr<Unit> units[2]{std::make_unique<Unit>(&sim),std::make_unique<Unit>(&sim)};
    UW u[6];
    EW e[6];
    ScopedWeakPtr<IUnit> iface;
    Entity plain{&sim};
    static void Init() {
        Unit::RegisterReflection();
        SER_RunHelpers();
        entity=bptest::Describe<Entity>();
        unit=bptest::Describe<Unit>();
        ew=bptest::Describe<EW>();
        uw=bptest::Describe<UW>();
        for (auto* type:{ew,uw}) Check(type->IsIndexed()==type->IsPointer());
    }
    static void Finish() {
        Check(!TaskInstanceCount() && !CScriptObject::InstanceCount());
    }
    void Fields(const Input& v) {
        auto& x=*units[0];
        auto ref=static_cast<Entity*>(&x)->GetDerivedObjectRef();
        Check(ref.mType==unit && ref.mObj==&x);
        Check(REF_UpcastStatic(ref,entity).mObj==static_cast<Entity*>(&x));
        Check(REF_UpcastStatic(ref,RTYPE_Of<CTask>()).mObj==static_cast<CTask*>(&x));
        Check(REF_UpcastStatic(ref,RTYPE_Of<IUnit>()).mObj==static_cast<IUnit*>(&x));
        bptest::CheckObject(&plain,entity);
        Check(!plain.AsUnit() && static_cast<Entity*>(&x)->AsUnit()==&x);
        Check(&x.GetAttributes()==&x.mUnitVariable.mAttributes);
        Check(&static_cast<const Unit&>(x).GetAttributes()==&x.GetAttributes());
        Check(reinterpret_cast<char*>(&x)+unit->mFields.at(0).mOffset==reinterpret_cast<char*>(&x.mPendingCoords));
        iface.Set(&x);
        x.mConstant.mEntity={v.id};
        x.mConstant.mBlueprint=&bp;
        x.mVariable.mUnknown115=v.flags&1;
        x.mUnknown1A1=v.flags&2;
        std::memcpy(&x.mVariable.mTransform28,v.pose,28);
        std::memcpy(&x.mUnitVariable.mUnknown20,v.mask,8);
        Check(x.GetUnitBlueprint()==&bp);
        Show(x.GetId().value); Show(x.IsDead()); Show(x.IsDestroyed());
        floats::Print(x.GetTransform());
        floats::Print(x.GetPosition());
        for (int j=-2;j<=68;++j) std::putchar(x.HasState(j)?'1':'0');
        for (int j:{-256,-191,256,267,513}) std::putchar(x.HasState(j)?'1':'0');
        bp.mAI.mTargetBones.resize(v.count);
        CRandomStream mt(v.seed);
        sim.mRandom=&mt;
        for (int j=0;j<12;++j) {
            int result=-9;
            Check(x.SelectTargetBone(result));
            Show(result);
        }
        Show(mt.mTwister.Next());
        sim.mRandom=nullptr;
    }
    void Point(U i,U id) {
        Unit* target=id ? units[id-1].get() : nullptr;
        ScopedWeakPtr<Unit> source(target),copy(source),assigned;
        assigned=copy;
        u[i].Set(assigned.Get());
        e[i].Set(target);
    }
    void Trace() {
        Check(iface.Get()==units[0].get());
        for (U j=0;j<6;++j) {
            auto* p=u[j].Get();
            Check(e[j].Get()==static_cast<Entity*>(p));
            Show(!p?0:p==units[0].get()?1:2);
            auto trace=[&](RType* type,void* link,RType* stat) {
                auto* api=type->IsIndexed();
                auto ref=api->SubscriptIndex(link,-1);
                Check(ref.mObj==p && ref.mType==(p?unit:stat));
                Check(api->GetCount(link)==int(p!=nullptr));
                Lexical(stat->GetName(),type->GetLexical({link,type}),p);
            };
            trace(uw,&u[j],unit);
            trace(ew,&e[j],entity);
        }
        for (auto& slot:units) {
            auto* p=slot.get();
            std::putchar('/');
            for (auto* a=p ? static_cast<IUnit*>(p)->mWeakHead:nullptr;a;a=a->mNext) {
                if (a==&iface) Show(6);
                else Show(U(static_cast<UW*>(a)-u));
            }
            std::putchar('/');
            for (auto* a=p ? static_cast<Entity*>(p)->mWeakHead:nullptr;a;a=a->mNext)
                Show(U(static_cast<EW*>(a)-e));
        }
    }
    void Save(FILE* f) {
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& p:units) w.PreRegisterOwned(REF_MakeDynamic(p.get()));
        for (U j=0;j<6;++j) { w.Write(uw,&u[j],nullptr); w.Write(ew,&e[j],nullptr); }
        w.Close();
    }
    void Load(FILE* f) {
        BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& p:units) r.PreRegister(REF_MakeDynamic(p.get()));
        for (U j=0;j<6;++j) { r.Read(uw,&u[j],nullptr); r.Read(ew,&e[j],nullptr); }
    }
    void Destroy(U id) { units[id].reset(); }
};
} // namespace runtime
int main(int argc,char** argv) {
    return runtime::Cases<runtime::Native>(argc>1?std::atoi(argv[1]):256,"unitruntime64.tmp");
}
