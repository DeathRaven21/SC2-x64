#include "ScrDiskWatcher.h"
#include "Disk.h"
#include "DiskWatch.h"
#include "InstanceCounter.h"
#include "KoreReflection.h"
#include "LuaTable.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
InstanceCounter watchers{"class Moho::ScrDiskWatcherTask"};

// 0x4f5800. LuaPlus turns a nonzero status into an exception at 0xed0e50.
// 0x4f5450 catches it inside the loop, so every remaining handler still
// sees this event. Consume the protected-call status at that same boundary.
void Notify(const LuaObject& callback,const std::string& path,uint32_t action) {
    auto* state=callback.State();
    if (!state || !lua_checkstack(state,3)) return;
    const int top=lua_gettop(state);
    if (!callback.Push()) return;
    lua_pushstring(state,path.c_str());                                         // 0x4f5b00
    lua_pushnumber(state,float(int32_t(action)));                               // 0x4f5ac0
    lua_pcall(state,2,0,0);
    lua_settop(state,top);
}

using namespace gpg;
class ScrDiskWatcherTaskTypeInfo final : public RType {
public:
    ScrDiskWatcherTaskTypeInfo() {
        RTYPE_Register(&typeid(ScrDiskWatcherTask),this,".?AVScrDiskWatcherTask@Moho@@");
    }
    const char* GetName() const override { return "ScrDiskWatcherTask"; }
    void Init() override {                                                      // 0x4f4e10
        mSize=sizeof(ScrDiskWatcherTask);
        auto* base=RTYPE_Of<CTask>();
        AddBase({base->GetName(),base});                                        // 0x4f5750
        Finish();
    }
};
void Save(WriteArchive* archive,void* self,int,RRef*,SerSaveConstructResult* out) {
    RRef owner;
    auto* state=static_cast<ScrDiskWatcherTask*>(self)->State();
    archive->WritePointer(Kore::LuaStateRef(state),kTrackUnowned,&owner);         // 0x4f4f20
    *out={kTrackUnowned,false};
}
void Construct(ReadArchive* archive,int,RRef*,SerConstructResult* out) {          // 0x4f50b0
    RRef owner;
    auto* task=new ScrDiskWatcherTask(Kore::ReadLuaState(*archive,&owner));
    out->SetUnowned(REF_MakeDynamic(task),1);                                   // 0x4f58f0
}
void Destroy(void* self) { delete static_cast<ScrDiskWatcherTask*>(self); }     // 0x4f57b0
} // namespace

void ScrDiskWatcherTask::RegisterReflection() {
    TASK_RegisterReflection();
    Kore::RegisterReflection();
    static ScrDiskWatcherTaskTypeInfo type;
    static gpg::SerSaveConstructHelper<ScrDiskWatcherTask> save(&Save);
    static gpg::SerConstructHelper<ScrDiskWatcherTask> load(&Construct,&Destroy);
    gpg::SER_RunHelpers();
}

ScrDiskWatcherTask::Counter::Counter() { watchers.Update(1); }
ScrDiskWatcherTask::Counter::~Counter() { watchers.Update(-1); }
int ScrDiskWatcherTask::InstanceCount() { return watchers.Update(0); }

ScrDiskWatcherTask::ScrDiskWatcherTask(lua_State* state)
    : ScrDiskWatcherTask(state,CDiskWatchService::Instance().Host()) {}

ScrDiskWatcherTask::ScrDiskWatcherTask(lua_State* state,CDiskWatchHost& host,CVirtualFileSystem* files)
    : CTask(nullptr),mState(state),mListener(nullptr,nullptr),mFiles(files) {
    mListener.Listen(host);
}

int ScrDiskWatcherTask::Execute() {
    if (!mListener.HasEvents() || !mState) return 1;
    auto table=LuaRawField(LuaObject(mState,LUA_GLOBALSINDEX),"__diskwatch");
    if (!table.Push()) return 1;
    const bool enabled=lua_toboolean(table.State(),-1)!=0;                       // 0x4f5ba0
    lua_pop(table.State(),1);
    if (!enabled) return 1;

    for (const auto& event:mListener.TakeEvents()) {                            // 0x4f5350
        auto* files=mFiles?mFiles:DISK_GetFileSystem();
        auto path=files?files->ToVirtual(event.path.c_str()):event.path;
        for (LuaTableIterator it(table);it;++it) Notify(it.Value(),path,event.action);
    }
    return 1;
}

} // namespace Moho
