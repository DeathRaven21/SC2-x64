#include "CommandScript.h"
#include "BlueprintType.h"
#include "CommandBuild.h"
#include "CommandQueue.h"
#include "CommandTaskFactory.h"
#include "EntityScript.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "RWeakPtrType.h"
#include "Unit.h"
#include "gpg/Log.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
struct Restore {
    lua_State* state;
    int top;
    explicit Restore(lua_State* L):state(L),top(lua_gettop(L)) {}
    ~Restore() { lua_settop(state,top); }
};
LuaObject Import(lua_State* L,const char* path) {
    Restore restore(L);
    auto ref=LuaImport(L,path);
    if (!ref.Push()) return {};
    return LuaObject(L,-1);
}
} // namespace

gpg::RType* CUnitScriptTask::GetClass() const { return gpg::RTYPE_Of<CUnitScriptTask>(); }
gpg::RRef CUnitScriptTask::GetDerivedObjectRef() { return {this,GetClass()}; }

LuaObject CUnitScriptTask::ImportClass() {
    auto* L=mData.State();
    if (!L) return {};
    Restore restore(L);
    auto name=LuaRawField(mData,"TaskName");
    const char* value=name.Push()?lua_tostring(L,-1):nullptr;
    std::string taskName=value?value:"ScriptTask";
    mPath="/lua/sim/tasks/"+taskName+".lua";
    auto module=Import(L,mPath.c_str());
    if (!module.State() || LuaIsNil(module)) return {};
    auto prototype=LuaRawField(module,taskName.c_str());
    if (LuaIsNil(prototype)) {
        gpg::LOG_Printf("Can't find task %s, using ScriptTask directly",taskName.c_str());
        prototype=LuaRawField(Import(L,"/lua/sim/tasks/ScriptTask.lua"),"ScriptTask");
    }
    return prototype;
}

CCommandTask* CommandTaskFactory::Script(CCommandTask& parent,const LuaObject& data) {
    return new CUnitScriptTask(parent,data);
}

CUnitScriptTask::CUnitScriptTask(CCommandTask& parent,const LuaObject& data)
    : CCommandTask(parent),mData(data) {
    if (mUnit && mUnit->mCommandQueue) mCommand=mUnit->mCommandQueue->Front();
    if (mCommand) mCommand->Subscribe(*this);
    Initialize(ImportClass());
    CallEntityMethod(*this,"OnCreate",data);
}
CUnitScriptTask::~CUnitScriptTask() {
    CallEntityMethod(*this,"OnDestroy");
    Unsubscribe();
}
void CUnitScriptTask::OnEvent(ECommandEvent) {
    mUnknown24=0;
    Wake(0,false);
}

int CUnitScriptTask::Execute() {
    // A callback can change the command stack, including destroying this task.
    ScopedWeakPtr<CScriptObject> alive(this);
    auto tick=Get("TaskTick");                                                 // 0x6f8cc0
    auto* L=tick.State();
    if (!L || !alive.Get()) return kTaskAgain;
    Restore restore(L);
    if (!tick.Push() || !lua_toboolean(L,-1) || !Table().Push()) return kTaskAgain;
    if (lua_pcall(L,1,1,0)) return kTaskDone;                                    // 0x6f7d64
    return LuaArgument(L,-1).ToInteger();                                      // 0x6f9060
}

namespace {
using namespace gpg;
using Task=CUnitScriptTask;
void Describe(BlueprintType<Task>& type) {
    type.Defaults();
    type.Base<CCommandTask>();
    Task sample;
    auto add=[&](auto* base,auto* desc) {
        int offset=int(std::uintptr_t(base)-std::uintptr_t(&sample));
        type.AddBase({desc->GetName(),desc,offset});
    };
    add(static_cast<CScriptObject*>(&sample),RTYPE_Of<CScriptObject>());
    add(static_cast<Listener<ECommandEvent>*>(&sample),RTYPE_Of<Listener<ECommandEvent>>());
    type.mVersion=1;
}
void Load(ReadArchive* a,void* p,int,RRef*) {                                 // 0x6f9360
    auto& task=*static_cast<Task*>(p);
    RRef owner{};
    a->Read(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&task),&owner);
    a->Read(RTYPE_Of<CScriptObject>(),static_cast<CScriptObject*>(&task),&owner);
    task.mCommand=RWeakPtrType<CUnitCommand>::ReadTarget(a,&owner);
    a->Read(RTYPE_Of<LuaObject>(),&task.mData,&owner);
}
void Save(WriteArchive* a,void* p,int,RRef*) {                                // 0x6f9440
    auto& task=*static_cast<Task*>(p);
    RRef owner{};
    a->Write(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&task),&owner);
    a->Write(RTYPE_Of<CScriptObject>(),static_cast<CScriptObject*>(&task),&owner);
    a->WritePointer(REF_MakeDynamic(task.mCommand),kTrackUnowned,&owner);
    a->Write(RTYPE_Of<LuaObject>(),&task.mData,&owner);
}
} // namespace

void COMMAND_RegisterScriptTask() {
    COMMAND_RegisterBuildTasks();
    CUnitCommand::RegisterReflection();
    static BlueprintType<Task> type("CUnitScriptTask",".?AVCUnitScriptTask@Moho@@",Describe);
    static SerSaveLoadHelper<Task> fields(Load,Save);
}
} // namespace Moho
