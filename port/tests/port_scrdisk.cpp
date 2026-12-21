#include "../src/moho/ScrDiskWatcher.h"
#include "../src/moho/KoreReflection.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/DiskWatch.h"
#include "../src/moho/Disk.h"
#include <cstdlib>
extern "C" {
#include <lua.h>
}

namespace scrdisk {
using namespace Moho;
using namespace gpg;
static RType* type;
static void Check(bool ok) { if (!ok) std::abort(); }
struct Files final : CVirtualFileSystem {
    void Reset(const DiskMappings&,const char*) override {}
    void AddSearchPath(const char*,const std::string&,bool,const char*) override {}
    std::string Resolve(const char*,DiskFileInfo*) override { return {}; }
    std::string ToVirtual(const char* path) override { return std::string("/v/")+path; }
    bool GetInfo(const char*,DiskFileInfo*) override { return false; }
    std::vector<std::string> List(const char*,const char*,bool) override { return {}; }
    std::vector<std::string> ListDirectories(const char*) override { return {}; }
};
static void CheckReattach() {
    CDiskWatchHost left,right;
    std::string order;
    struct Listener : CDiskWatchListener {
        char id;
        std::string& order;
        Listener(char id,std::string& order)
            : CDiskWatchListener(nullptr,nullptr),id(id),order(order) {}
        void OnDiskEvent(const SDiskWatchEvent&) override { order+=id; }
    } a('a',order),b('b',order);
    a.Listen(left);
    b.Listen(left);
    left.Notify({"test",1,0});
    a.Listen(left);
    left.Notify({"test",1,0});
    a.Listen(right);
    right.Notify({"test",1,0});
    left.Notify({"test",1,0});
    Check(order=="abbaab");
    b.Listen(right);
    Check(left.Empty());
}
static void Prepare() {
    CheckReattach();
    DISK_SetFileSystem(std::make_unique<Files>());
    ScrDiskWatcherTask::RegisterReflection();
    type=RTYPE_Of<ScrDiskWatcherTask>();
    Check(type->mSize==sizeof(ScrDiskWatcherTask) && type->mSerSaveConstructArgs && type->mSerLoadConstruct);
    Check(type->mFuncs[2] && type->mBases.size()==1 && type->mBases[0].mType==RTYPE_Of<CTask>());
    Check(std::string(type->GetName())=="ScrDiskWatcherTask");
    auto ref=REF_MakeDynamic<ScrDiskWatcherTask>(nullptr);
    Check(!ref.mObj && ref.mType==type);
    reinterpret_cast<void (*)(void*)>(type->mFuncs[2])(nullptr);
}
struct Session {
    ScriptState vm;
    ScrDiskWatcherTask* task=nullptr;
    auto& Host() { return CDiskWatchService::Instance().Host(); }
    void Run(const std::string& s) { Check(!vm.Run(s,"@fixture") && !lua_gettop(vm.Get())); }
    void Begin() {
        Check(Host().Empty());
        task=new ScrDiskWatcherTask(vm.Get());
        auto ref=REF_MakeDynamic(task);
        Check(ref.mObj==task && ref.mType==type);
    }
    void End() {
        reinterpret_cast<void (*)(void*)>(type->mFuncs[2])(task);
        task=nullptr;
        Check(!TaskInstanceCount() && !ScrDiskWatcherTask::InstanceCount() && Host().Empty());
    }
    void Send(const std::string& path,uint32_t n) { Host().Notify({path,n,60}); }
    void Tick() {
        Check(task->State()==vm.Get() && !Host().Empty());
        Check(TaskInstanceCount()==1 && ScrDiskWatcherTask::InstanceCount()==1);
        lua_pushnumber(vm.Get(),-5);
        Check(task->Execute()==1 && lua_gettop(vm.Get())==1);
        lua_pop(vm.Get(),1);
    }
    void Save(FILE* f,bool) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(f,[](FILE*){}));
        Kore::LuaArchive binding(a,vm.Get());
        SerSaveConstructResult result;
        type->mSerSaveConstructArgs(&a,task,0,nullptr,&result);
        Check(result.mState==kTrackUnowned && !result.mSaveFields);
    }
    void Load(FILE* f) {
        BinaryReadArchive a(std::shared_ptr<FILE>(f,[](FILE*){}));
        Kore::LuaArchive binding(a,vm.Get());
        SerConstructResult result;
        type->mSerLoadConstruct(&a,0,nullptr,&result);
        Check(result.mObj && result.mType==type && result.mState==kTrackUnowned && !result.mLoadFields);
        task=static_cast<ScrDiskWatcherTask*>(result.mObj);
    }
    std::string Result() {
        lua_getglobal(vm.Get(),"result");
        std::string s=lua_tostring(vm.Get(),-1);
        lua_pop(vm.Get(),1);
        return s;
    }
};
} // namespace scrdisk
#include "scr_disk_script.inc"
int main(int argc,char** argv) {
    scrdisk::Prepare();
    return scrdisk::Run(argc>1?std::atoi(argv[1]):2048,"scrdisk64.tmp");
}
