#include "blueprint_types.h"
#include "navcontrol.h"
#include "navser_fixture.h"
#include "../src/moho/AiNavigatorReflect.h"
#include "../src/moho/KoreReflection.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace navser {
using namespace Moho;
using namespace gpg;
using Entry=Listener<EAiNavigatorEvent>;
struct Link : Entry { void OnEvent(EAiNavigatorEvent) override {} };
static SOCellPos Cell(U word) { return {std::int16_t(word),std::int16_t(word>>16)}; }
static U Pack(SOCellPos p) { return std::uint16_t(p.x)|(U(std::uint16_t(p.z))<<16); }
struct Object {
    ScriptState vm;
    lua_State* L=vm.Get();
    RType* type;
    RRef ref;
    CAiNavigatorImpl* p;
    Link link;
    explicit Object(const Case& d):type(d.air?RTYPE_Of<CAiNavigatorAir>():RTYPE_Of<CAiNavigatorLand>()) {
        SerConstructResult out;
        type->mSerLoadConstruct(nullptr,0,nullptr,&out);
        Check(out.mObj && out.mType==type && out.mState==kTrackUnowned && out.mLoadFields);
        ref={out.mObj,type};
        p=static_cast<CAiNavigatorImpl*>(REF_UpcastStatic(ref,RTYPE_Of<CAiNavigatorImpl>()).mObj);
        Check(p && p->GetClass()==RTYPE_Of<CAiNavigatorImpl>());
        auto alias=p->GetDerivedObjectRef();
        Check(alias.mObj==p && alias.mType==p->GetClass());
        auto dynamicRef=REF_MakeDynamic(p);
        Check(dynamicRef.mObj==ref.mObj && dynamicRef.mType==ref.mType);
        Check(REF_UpcastStatic(ref,RTYPE_Of<CTask>()).mObj==static_cast<CTask*>(p));
        Check(REF_UpcastStatic(ref,RTYPE_Of<CScriptObject>()).mObj==static_cast<CScriptObject*>(p));
        if (d.live) {
            CScriptObject::Register(L);
            Check(!vm.Run(d.Init(),"@fixture"));
            lua_getglobal(L,"current");
            Check(p->CScriptObject::Attach(LuaObject(L,-1)));
            lua_settop(L,0);
            Check(!vm.Run(d.Name(),"@fixture"));
        }
    }
    RRef LinkRef() { return {static_cast<Entry*>(&link),RTYPE_Of<Entry>()}; }
    ~Object() { ref.Delete();Check(!lua_gettop(L)); }
};
struct Native {
    navcontrol::NativeEngine engine;
    static void Init() {
        NAVIGATOR_RegisterReflection();
        SER_RunHelpers();
        bptest::Describe<IAiNavigator>();
        bptest::Describe<CAiNavigatorImpl>();
        bptest::Describe<CAiNavigatorLand>();
        bptest::Describe<CAiNavigatorAir>();
        { CAiNavigatorAir tmp;Check(CAiNavigatorImpl::InstanceCount()==1); }
        Check(!CAiNavigatorImpl::InstanceCount());
    }
    static void Finish() { Check(!CAiNavigatorImpl::InstanceCount() && !TaskInstanceCount()); }
    void Save(FILE* file,U n) {
        Case d(n);
        navcontrol::Native t(engine,d);
        Object obj(d);
        auto* p=obj.p;
        p->mUnit=&t.unit;p->SetSyncCell(Cell(d.sync));p->mStatus=EAiNavigatorStatus(d.status);
        if (d.tracked) p->mTracked.Set(&t.target);
        if (d.air) {
            auto& air=*static_cast<CAiNavigatorAir*>(p);
            air.mRequested=d.point;air.mGoal=d.old;air.mUnknown84=n&64;
        } else {
            auto& land=*static_cast<CAiNavigatorLand*>(p);
            land.mGoal=d.point;land.mGoalCell=Cell(d.cell);land.mMovement=ERuleBPUnitMovementType(n%11);
        }
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Kore::LuaArchive session(w,obj.L);
        for (RRef ref:{REF_Make(&t.unit),REF_Make(&t.target),obj.LinkRef()}) w.PreRegisterOwned(ref);
        if (d.direct) obj.type->mSerSave(&w,obj.ref.mObj,0,nullptr);
        else w.Write(obj.type,obj.ref.mObj,nullptr);
        w.WritePointer(n&64?obj.LinkRef():RRef{nullptr,RTYPE_Of<Entry>()},1,nullptr);
    }
    void Load(FILE* file,U n) {
        Case d(n);
        navcontrol::Native t(engine,d);
        if (!d.active) t.unit.mNavigationAgent=nullptr;
        t.unit.mUnitVariable.mMovement=RULEUMT_Jump;t.unit.mUnitVariable.mPathMove=PMT_Air;
        t.a.mBucketId=0;
        Object obj(d);
        auto* p=obj.p;
        BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Kore::LuaArchive session(r,obj.L);
        for (RRef ref:{REF_Make(&t.unit),REF_Make(&t.target),obj.LinkRef()}) r.PreRegister(ref);
        if (d.direct) obj.type->mSerLoad(&r,obj.ref.mObj,0,nullptr);
        else r.Read(obj.type,obj.ref.mObj,nullptr);
        auto* ptr=r.ReadPointer(nullptr);
        void* found=ptr->mObj?REF_UpcastStatic({ptr->mObj,ptr->mType},RTYPE_Of<Entry>()).mObj:nullptr;
        Check(found==(n&64?obj.LinkRef().mObj:nullptr));
        Check(REF_UpcastStatic(REF_Make(&t.unit),RTYPE_Of<Entity>()).mObj==static_cast<Entity*>(&t.unit));
        Check(p->mUnit==&t.unit && Pack(p->GetSyncCell())==d.sync);
        Check(p->mTracked.Get()==(d.tracked?&t.target:nullptr));
        if (d.live) {
            p->PushTable(obj.L);
            lua_setglobal(obj.L,"copy");
            Check(!obj.vm.Run(d.Verify(),"@fixture"));
        }
        Log(p->mStatus);
        if (d.air) {
            auto& air=*static_cast<CAiNavigatorAir*>(p);
            navcontrol::Raw(&air.mRequested,3);navcontrol::Raw(&air.mGoal,3);Log(air.mUnknown84);
        } else {
            auto& land=*static_cast<CAiNavigatorLand*>(p);
            navcontrol::Raw(&land.mGoal,3);std::printf("%x,%x,",Pack(land.mGoalCell),U(land.mMovement));
        }
        Log(t.a.mUnknown28);Log(t.a.mFlagsA0);
    }
};
} // namespace navser
int main(int argc,char** argv) {
    return cmdmoveser::Cases<navser::Native>(argc,argv,"navser64.tmp");
}
