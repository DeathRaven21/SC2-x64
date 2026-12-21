#include "../src/moho/CommandCallAirStaging.h"
#include "../src/moho/CommandCallTeleport.h"
#include "../src/moho/CommandTeleport.h"
#include "../src/moho/CommandTransportReflect.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "teleportser_fixture.h"
#include "gpg/Archive.h"
#include <cstring>
#include <type_traits>

namespace teleportser {
using namespace Moho;
using namespace gpg;
struct Native {
    Sim sim;
    Unit unit{&sim},source{&sim};
    CUnitCommand command;
    EAiResult result=AIRESULT_Unknown;
    static void Init() {
        COMMAND_RegisterTransportTasks();
        SER_RunHelpers();
        bptest::Describe<CUnitCallTeleport>();
        bptest::Describe<CUnitCallAirStagingPlatform>();
        bptest::Describe<CUnitTeleportTask>();
    }
    static void Finish() { Check(!TaskInstanceCount() && !CommandTaskInstanceCount()); }
    void Fields(CUnitCallTeleport& t,U n,bool save) {
        Trial d(n);
        if (save) {
            t.mCarrier.Set(d.flags&2?&source:nullptr);
            t.mReleased=d.flags&4;t.mReserved=d.flags&8;t.mElapsed=d.elapsed;t.mDuration=d.duration;
        }
        Check(t.mCarrier.Get()==(d.flags&2?&source:nullptr));
        Check(t.mReleased==bool(d.flags&4) && t.mReserved==bool(d.flags&8));
        Check(t.mElapsed==d.elapsed && t.mDuration==d.duration);
    }
    void Fields(CUnitCallAirStagingPlatform& t,U n,bool save) {
        Trial d(n);
        if (save) {
            t.mPlatform.Set(d.flags&2?&source:nullptr);
            t.mBoarded=d.flags&4;
        }
        Check(t.mPlatform.Get()==(d.flags&2?&source:nullptr) && t.mBoarded==bool(d.flags&4));
    }
    void Fields(CUnitTeleportTask& t,U n,bool save) {
        Trial d(n);
        auto* entity=d.flags&16?static_cast<Entity*>(&source):nullptr;
        auto* cmd=d.flags&32?&command:nullptr;
        const draw::Rotation rotation{Component(n,0),Component(n,1),Component(n,2),Component(n,3)};
        const Vector3 pos{Component(n,4),Component(n,5),Component(n,6)};
        if (save) {
            t.mTarget.mType=n%4;t.mTarget.mEntity.Set(entity);t.mTarget.mPosition=pos;
            t.mTarget.mMobile=d.flags&64;t.mTarget.mBone=d.duration;
            t.mTeleporter.Set(d.flags&2?&source:nullptr);t.mCommand=cmd;
            t.mRotation=rotation;t.mCell={std::int16_t(d.x),std::int16_t(d.z)};
            t.mCheckRange=d.flags&4;t.mSelf=d.flags&8;t.mElapsed=d.elapsed;t.mDuration=d.duration;
        }
        Check(t.mTarget.mType==int(n%4) && t.mTarget.mEntity.Get()==entity);
        Check(t.mTarget.mMobile==bool(d.flags&64) && t.mTarget.mBone==d.duration);
        Check(!std::memcmp(&t.mTarget.mPosition,&pos,sizeof(pos)));
        Check(t.mTeleporter.Get()==(d.flags&2?&source:nullptr) && t.mCommand==cmd);
        Check(!std::memcmp(&t.mRotation,&rotation,sizeof(rotation)) && t.mCell.x==d.x && t.mCell.z==d.z);
        Check(t.mCheckRange==bool(d.flags&4) && t.mSelf==bool(d.flags&8));
        Check(t.mElapsed==d.elapsed && t.mDuration==d.duration);
    }
    template<class T> void Run(FILE* file,U n,bool read) {
        Trial d(n);
        auto* type=RTYPE_Of<T>();
        RRef ref{};
        alignas(T) unsigned char buf[sizeof(T)];
        if (d.heap) ref=type->NewRef();
        else {
            using Place=RRef*(*)(RRef*,void*);
            std::memset(buf,n&2?0x55:0xaa,sizeof(buf));
            reinterpret_cast<Place>(type->mFuncs[3])(&ref,buf);
            Check(ref.mObj==buf);
        }
        Check(ref.mObj && ref.mType==type && REF_UpcastStatic(ref,RTYPE_Of<CCommandTask>()).mObj==ref.mObj);
        auto& t=*static_cast<T*>(ref.mObj);
        Check(!t.mUnit && !t.mSim && !t.mResultOut);
        if constexpr (std::is_same_v<T,CUnitCallTeleport>) {
            Check(!t.mCarrier.Get() && !t.mReleased && !t.mReserved && !t.mElapsed && !t.mDuration);
        } else if constexpr (std::is_same_v<T,CUnitCallAirStagingPlatform>) {
            Check(!t.mPlatform.Get() && !t.mBoarded);
        } else {
            Check(!t.mTarget.mType && !t.mTarget.mEntity.Get() && !t.mTarget.mMobile);
            const Vector3 zero{};
            Check(!std::memcmp(&t.mTarget.mPosition,&zero,sizeof(zero)));
            Check(t.mTarget.mBone==-1 && !t.mTeleporter.Get());
            // The original leaves these untouched until loading. Native
            // placeholders remain safe if construction or loading stops early.
            Check(!t.mCommand && t.mCell.x==-1 && t.mCell.z==-1);
            Check(!t.mCheckRange && !t.mSelf && !t.mElapsed && !t.mDuration);
        }
        auto fp=std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file);
        auto roots={REF_Make(&unit),REF_Make(&sim),REF_Make(&source),REF_Make(&command),REF_Make(&result)};
        if (read) {
            BinaryReadArchive a(fp);
            for (auto root:roots) a.PreRegister(root);
            if (d.mode) type->mSerLoad(&a,&t,0,nullptr);
            else a.Read(type,&t,nullptr);
        } else {
            t.mUnit=&unit;t.mSim=&sim;t.mUnknown24=n%6;t.mResultOut=&result;t.mResult=EAiResult(n%4);
            Fields(t,n,true);
            BinaryWriteArchive a(fp);
            for (auto root:roots) a.PreRegisterOwned(root);
            if (d.mode) type->mSerSave(&a,&t,0,nullptr);
            else a.Write(type,&t,nullptr);
        }
        Check(t.mUnit==&unit && t.mSim==&sim && t.mUnknown24==int(n%6));
        Check(t.mResultOut==&result && t.mResult==EAiResult(n%4));
        Fields(t,n,false);
        // Finish with valid completion paths. The fixture has no reserved
        // area, pending pickup, motion or callbacks installed.
        if constexpr (std::is_same_v<T,CUnitCallTeleport>) { t.mReleased=true;t.mReserved=false; }
        if constexpr (std::is_same_v<T,CUnitCallAirStagingPlatform>) t.mBoarded=true;
        if constexpr (std::is_same_v<T,CUnitTeleportTask>) t.mUnknown24=4;
        result=AIRESULT_Unknown;
        if (d.heap) ref.Delete();
        else reinterpret_cast<void(*)(void*)>(type->mFuncs[5])(&t);
        Check(!source.IUnit::mWeakHead && !source.Entity::mWeakHead && result==AIRESULT_Success);
    }
    void Apply(FILE* file,U n,bool read) {
        switch (n%3) {
        case 0: Run<CUnitCallTeleport>(file,n,read);break;
        case 1: Run<CUnitCallAirStagingPlatform>(file,n,read);break;
        default: Run<CUnitTeleportTask>(file,n,read);break;
        }
    }
    void Save(FILE* f,U n) { Apply(f,n,false); }
    void Load(FILE* f,U n) { Apply(f,n,true); }
};
} // namespace teleportser
int main(int argc,char** argv) {
    return teleportser::Cases<teleportser::Native>(argc,argv,"teleportser64.tmp");
}
