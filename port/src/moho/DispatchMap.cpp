#include "DispatchMap.h"
#include "RWeakPtrType.h"
#include "gpg/Str.h"

namespace Moho {
namespace {
using namespace gpg;

class DispatchMapType final : public RType {
    static void Load(ReadArchive* a,void* p,int,RRef* owner) {                 // 0x654680
        auto& entries=*static_cast<DispatchMap*>(p);
        unsigned n=0;
        a->ReadUInt(&n);
        entries.clear();
        for (unsigned i=0;i<n;++i) {
            CCommandTask* task;
            ReadCommandTaskPointer(*a,task,owner);
            auto* command=RWeakPtrType<CUnitCommand>::ReadTarget(a,owner);
            entries.emplace(task,command);
        }
    }
    static void Save(WriteArchive* a,void* p,int,RRef* owner) {                // 0x654780
        auto& entries=*static_cast<DispatchMap*>(p);
        a->WriteUInt(unsigned(entries.size()));
        for (auto [task,command]:entries) {
            WriteCommandTaskPointer(*a,task,owner);
            RWeakPtrType<CUnitCommand>::WriteTarget(a,command,owner);
        }
    }
public:
    DispatchMapType() {                                                       // 0x656010
        RTYPE_Register(&typeid(DispatchMap),this,
            ".?AV?$map@PAVCCommandTask@Moho@@PAVCUnitCommand@2@U?$less@PAVCCommandTask@Moho@@@std@@"
            "V?$allocator@U?$pair@QAVCCommandTask@Moho@@PAVCUnitCommand@2@@std@@@5@@std@@");
    }
    const char* GetName() const override {                                    // 0x653cb0
        static const auto name=STR_Printf("map<%s,%s>",RPointerType<CCommandTask>::Get()->GetName(),
                                         RPointerType<CUnitCommand>::Get()->GetName());
        return name.c_str();
    }
    void Init() override {                                                     // 0x653d50
        mSize=sizeof(DispatchMap);
        mVersion=1;
        mSerLoad=Load;
        mSerSave=Save;
    }
    std::string GetLexical(const RRef& ref) const override {                   // 0x653d70
        auto& entries=*static_cast<const DispatchMap*>(ref.mObj);
        return STR_Printf("%s, size=%d",RType::GetLexical(ref).c_str(),int(entries.size()));
    }
};
} // namespace

void DISPATCH_RegisterMap() {
    COMMANDTASK_RegisterTypes();
    CUnitCommand::RegisterReflection();
    static DispatchMapType type;
}

void SaveDispatchTasks(WriteArchive& a,const DispatchMap& entries) {
    for (auto [task,command]:entries) {
        RRef taskOwner{},commandOwner{};
        a.WritePointer(REF_MakeDynamic(task),kTrackOwned,&taskOwner);
        RWeakPtrType<CUnitCommand>::WriteTarget(&a,command,&commandOwner);
    }
    RRef owner{};
    a.WritePointer(RPointerType<CCommandTask>::MakeRef(nullptr),kTrackOwned,&owner);
}

void LoadDispatchTasks(ReadArchive& a,DispatchMap& entries) {
    for (;;) {
        RRef taskOwner{},commandOwner{};
        auto* result=a.ReadPointer(&taskOwner);
        if (!result->mObj) break;
        auto ref=REF_UpcastStatic({result->mObj,result->mType},RTYPE_Of<CCommandTask>());
        result->mState=kTrackOwned;
        if (!ref.mObj) break;
        auto* command=RWeakPtrType<CUnitCommand>::ReadTarget(&a,&commandOwner);
        entries.emplace(static_cast<CCommandTask*>(ref.mObj),command);
    }
}
} // namespace Moho
