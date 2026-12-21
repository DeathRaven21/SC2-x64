#include "LaunchInfo.h"
#include "gpg/RVectorType.h"
#include "gpg/Time.h"
#include <new>

namespace Moho {
using namespace gpg;

std::shared_ptr<LaunchInfoNew> LaunchInfoNew::Restart() const {
    auto result=std::make_shared<LaunchInfoNew>();
    result->mScenarioMods=mScenarioMods;
    result->mScenarioInfo=mScenarioInfo;
    result->mArmies=mArmies;                                                     // 0x5e58a0
    result->mUnknown64=mUnknown64;
    result->mUnknown68=mUnknown68;
    result->mUnknown6c=mUnknown6c;
    result->mUnknown88=mUnknown88;
    result->mTeamInfo=mTeamInfo;
    // Independent epoch for this call site. The saved seed isn't reused.
    static const auto start=time::GetTicks();
    result->mRandomSeed=unsigned(std::uint64_t(time::GetTicks())-std::uint64_t(start));
    return result;
}

namespace {
// Both helpers in the original immediately return. The vector still writes
// its count and each typed record, with no command-source payload.
void LoadArmy(ReadArchive*,void*,int,RRef*) {}                                 // 0x5e4d10
void SaveArmy(WriteArchive*,void*,int,RRef*) {}                                // 0x5e4d20

void LoadBase(ReadArchive* a,void* p,int,RRef*) {                               // 0x5e50b0, 0x5e6cb0
    auto& v=*static_cast<LaunchInfoBase*>(p);
    a->ReadString(&v.mScenarioMods);
    a->ReadString(&v.mScenarioInfo);
    RRef owner;
    a->Read(RTYPE_Of<decltype(v.mArmies)>(),&v.mArmies,&owner);
    a->ReadInt(&v.mUnknown64);
    a->ReadInt(&v.mUnknown68);
    a->ReadString(&v.mUnknown6c);
    a->ReadBool(&v.mUnknown88);
}

void SaveBase(WriteArchive* a,void* p,int,RRef*) {                             // 0x5e50c0, 0x5e6d50
    auto& v=*static_cast<LaunchInfoBase*>(p);
    a->WriteString(v.mScenarioMods);
    a->WriteString(v.mScenarioInfo);
    RRef owner;
    a->Write(RTYPE_Of<decltype(v.mArmies)>(),&v.mArmies,&owner);
    a->WriteInt(v.mUnknown64);
    a->WriteInt(v.mUnknown68);
    a->WriteString(v.mUnknown6c);
    a->WriteBool(v.mUnknown88);
}

void LoadNew(ReadArchive* a,void* p,int,RRef*) {                               // 0x5e55a0, 0x5e6e90
    auto& v=*static_cast<LaunchInfoNew*>(p);
    RRef base,team;
    a->Read(RTYPE_Of<LaunchInfoBase>(),static_cast<LaunchInfoBase*>(&v),&base);
    a->Read(RTYPE_Of<decltype(v.mTeamInfo)>(),&v.mTeamInfo,&team);
    a->ReadUInt(&v.mRandomSeed);
}

void SaveNew(WriteArchive* a,void* p,int,RRef*) {                             // 0x5e55b0, 0x5e6f20
    auto& v=*static_cast<LaunchInfoNew*>(p);
    RRef base,team;
    a->Write(RTYPE_Of<LaunchInfoBase>(),static_cast<LaunchInfoBase*>(&v),&base);
    a->Write(RTYPE_Of<decltype(v.mTeamInfo)>(),&v.mTeamInfo,&team);
    a->WriteUInt(v.mRandomSeed);
}

RRef* New(RRef* out) { *out=REF_MakeDynamic(new LaunchInfoNew); return out; }   // 0x5e6770
void Delete(void* ptr) { delete static_cast<LaunchInfoNew*>(ptr); }            // 0x5e67f0
RRef* Construct(RRef* out,void* storage) {                                     // 0x5e6810
    *out=REF_MakeDynamic(storage ? new(storage) LaunchInfoNew : nullptr);
    return out;
}
void Destroy(void* p) { static_cast<LaunchInfoNew*>(p)->~LaunchInfoNew(); }   // 0x5e6870

template<class T> struct LaunchType final : RType {
    const char* name;
    LaunchType(const char* name,const char* descriptor) : name(name) {
        RTYPE_Register(&typeid(T),this,descriptor);
    }
    const char* GetName() const override { return name; }
    void Init() override {
        mSize=sizeof(T);
        if constexpr (std::is_same_v<T,LaunchInfoNew>) {                       // 0x5e51d0
            mFuncs[0]=reinterpret_cast<void*>(&New);
            mFuncs[2]=reinterpret_cast<void*>(&Delete);
            mFuncs[3]=reinterpret_cast<void*>(&Construct);
            mFuncs[5]=reinterpret_cast<void*>(&Destroy);
            auto base=RTYPE_Of<LaunchInfoBase>();
            AddBase({base->GetName(),base});                                   // 0x5e6df0
        }
        Finish();
    }
};
} // namespace

void LAUNCH_RegisterReflection() {
    RTYPE_RegisterStringVector();
    static LaunchType<ArmyLaunchInfo> army("ArmyLaunchInfo",".?AUArmyLaunchInfo@Moho@@");
    static SerSaveLoadHelper<ArmyLaunchInfo> armySer(LoadArmy,SaveArmy);
    static LaunchType<LaunchInfoBase> base("LaunchInfoBase",".?AULaunchInfoBase@Moho@@");
    static SerSaveLoadHelper<LaunchInfoBase> baseSer(LoadBase,SaveBase);
    static LaunchType<LaunchInfoNew> session("LaunchInfoNew",".?AULaunchInfoNew@Moho@@");
    static SerSaveLoadHelper<LaunchInfoNew> newSer(LoadNew,SaveNew);
    RTYPE_RegisterVector<ArmyLaunchInfo>(
        ".?AV?$vector@UArmyLaunchInfo@Moho@@V?$allocator@UArmyLaunchInfo@Moho@@@std@@@std@@");
}
} // namespace Moho
