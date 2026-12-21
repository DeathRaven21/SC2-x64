#include "../src/moho/CommandBuild.h"
#include "../src/moho/CommandEscort.h"
#include "../src/moho/CommandGuard.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "guardser_fixture.h"
#include "gpg/Archive.h"
#include <cstring>
#include <type_traits>

namespace guardser {
using namespace Moho;
using namespace gpg;

template<class T> void Describe() {
    auto* type=bptest::Describe<T>();
    using Place=RRef*(*)(RRef*,void*);
    using Destroy=void(*)(void*);
    RRef ref{};
    alignas(T) unsigned char buf[sizeof(T)];
    reinterpret_cast<Place>(type->mFuncs[3])(&ref,buf);
    Check(ref.mObj==buf && ref.mType==type);
    auto* obj=static_cast<T*>(ref.mObj);
    Check(obj->mUnit==nullptr && obj->mResultOut==nullptr);
    auto listener=REF_UpcastStatic(ref,RTYPE_Of<Listener<ECommandEvent>>());
    Check(listener.mObj==static_cast<Listener<ECommandEvent>*>(obj));
    reinterpret_cast<Destroy>(type->mFuncs[5])(buf);
}

struct Native {
    Sim sim;
    Unit unit{&sim},target{&sim};
    CUnitCommand cmd;
    CUnitGetBuiltTask parent;
    EAiResult result=AIRESULT_Unknown;
    RType* types[2]{RTYPE_Of<CUnitEscortTask>(),RTYPE_Of<CUnitGuardTask>()};
    static void Init() {
        COMMAND_RegisterGuardTasks();
        SER_RunHelpers();
        Describe<CUnitEscortTask>();
        Describe<CUnitGuardTask>();
    }
    static void Finish() { Check(!TaskInstanceCount() && !CommandTaskInstanceCount()); }
    static NavigationGoal Goal(U n) {
        NavigationGoal g{{int(Cell(n,0)),int(Cell(n,1)),int(Cell(n,2)),int(Cell(n,3))},
                         {int(Cell(n,4)),int(Cell(n,5)),int(Cell(n,6)),int(Cell(n,7))}};
        g.layer=ELayer(Cell(n,8));return g;
    }
    template<class T> void Fields(T& t,U n,bool reading) {
        U b=Pattern(n);
        auto field=[&](auto& dst,auto value) {
            if (reading) Check(dst==value);
            else dst=value;
        };
        auto weak=[&](auto& dst,auto* value) {
            if (reading) Check(dst.Get()==value);
            else dst.Set(value);
        };
        auto point=[&](Vector3& p,float x,float y,float z) {
            field(p.x,x);field(p.y,y);field(p.z,z);
        };
        field(t.mUnit,&unit);field(t.mSim,&sim);field(t.mUnknown24,int(n%5));
        field(t.mResultOut,&result);field(t.mResult,EAiResult(n%4));
        field(t.mParent,b&1?&parent:nullptr);
        weak(t.mWork,b&2?&cmd:nullptr);
        weak(t.mCommand,b&4?&cmd:nullptr);
        field(t.mTarget.mType,int((n/2)%3));
        weak(t.mTarget.mEntity,b&8?static_cast<Entity*>(&target):nullptr);
        point(t.mTarget.mPosition,X(n),-1,Y(n));
        field(t.mTarget.mBone,int(n%8)-1);
        field(t.mTarget.mMobile,bool(b&16));
        field(t.mFollow,bool(b&32));
        auto* other=b&64?&target:nullptr;
        point(t.mPosition,Y(n),X(n),3);
        point(t.mReserved,3,Y(n),X(n));
        if constexpr (std::is_same_v<T,CUnitGuardTask>) {
            field(t.mFactory,bool(b&128));field(t.mEngineerFactory,bool(b&256));
            field(t.mEngineerTeam,bool(b&512));field(t.mFerryFactory,bool(b&1024));
            field(t.mFerryTarget,bool(b&2048));field(t.mWaitForBuild,bool(b&4096));
            weak(t.mGuarded,other);
            field(t.mLastCell.x,std::int16_t(b));
            field(t.mLastCell.z,std::int16_t(~b));
        } else {
            field(t.mWaitForBuild,bool(b&128));
            weak(t.mEscorted,other);
            auto goal=Goal(n);
            if (reading) Check(!std::memcmp(&t.mLastGoal,&goal,sizeof goal));
            else t.mLastGoal=goal;
        }
        Check(!cmd.First());
    }
    void Visit(RRef ref,U n,bool reading) {
        if (Kind(n)) Fields(*static_cast<CUnitGuardTask*>(ref.mObj),n,reading);
        else Fields(*static_cast<CUnitEscortTask*>(ref.mObj),n,reading);
    }
    void Drop(RRef ref) {
        ref.Delete();
        Check(!target.IUnit::mWeakHead && !target.Entity::mWeakHead && !cmd.mWeakHead);
    }
    void Save(FILE* file,U n) {
        auto* type=types[Kind(n)];
        auto ref=type->NewRef();
        Visit(ref,n,false);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto root:{REF_Make(&unit),REF_Make(&target),REF_Make(&sim),REF_Make(&cmd),
                        REF_Make(&parent),REF_Make(&result)}) a.PreRegisterOwned(root);
        if (Mode(n)) type->mSerSave(&a,ref.mObj,0,nullptr);
        else a.Write(type,ref.mObj,nullptr);
        Drop(ref);
    }
    void Load(FILE* file,U n) {
        auto* type=types[Kind(n)];
        auto ref=type->NewRef();
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        for (auto root:{REF_Make(&unit),REF_Make(&target),REF_Make(&sim),REF_Make(&cmd),
                        REF_Make(&parent),REF_Make(&result)}) a.PreRegister(root);
        if (Mode(n)) type->mSerLoad(&a,ref.mObj,0,nullptr);
        else a.Read(type,ref.mObj,nullptr);
        Visit(ref,n,true);
        Drop(ref);
    }
};
} // namespace guardser
int main(int argc,char** argv) {
    return guardser::Cases<guardser::Native>(argc,argv,"guardser64.tmp");
}
