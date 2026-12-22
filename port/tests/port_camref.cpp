#include "../src/moho/CameraImpl.h"
#include "../src/moho/CameraList.h"
#include "../src/moho/CameraLua.h"
#include "../src/moho/ScriptState.h"
#include "camref_fixture.h"
extern "C" {
#include <lua.h>
}
namespace camref {
using namespace Moho;
using namespace gpg;
struct Native {
    ScriptState vm;
    CameraList list;
    CameraImpl camera{128,128};
    CTaskStage stage;
    explicit Native(const char* name) {
        auto* L=vm.Get();
        RegisterCameraLookup(L,list);
        Check(!vm.Run("current={}","@camera"));
        lua_getglobal(L,"current");
        Check(camera.Attach(LuaObject(L,-1)));
        lua_settop(L,0);
        camera.tracking.name=name;
        list.Add(camera);
    }
    void Inspect(const char* name) {
        auto* object=static_cast<CScriptObject*>(&camera);
        auto ref=REF_MakeDynamic(object);
        auto* type=RTYPE_Of<CameraImpl>();
        Check(ref.mObj==&camera && ref.mType==type && type->mSize==sizeof(CameraImpl));
        Check(REF_UpcastStatic(ref,RTYPE_Of<CScriptObject>()).mObj==object);
        Check(REF_UpcastStatic(ref,RTYPE_Of<CScriptEvent>()).mObj==static_cast<CScriptEvent*>(&camera));
        Check(CScriptEvent::Find(camera.Table())==&camera && CScriptEvent::Find(camera.Holder())==&camera);
        Check(&camera.tracking.complete==static_cast<CTaskEvent*>(&camera));
        auto code=std::string("assert(GetCamera('")+name+"')==current and GetCamera('worldcamera')==nil)";
        Check(!vm.Run(code,"@fixture"));
        for (auto* item:{&camera.Table(),&camera.Holder()}) {
            Check(item->Push());
            Check(&RequireCamera(vm.Get())==&camera);
            lua_pop(vm.Get(),1);
        }
        std::printf("%s %s ",type->GetName(),camera.tracking.name.c_str());
    }
    void Wait(int count,bool set) {
        camera.tracking.complete.Set(set);
        for (int i=0;i<count;++i)
            Check(stage.NewThread(new CWaitForTask(i%2?camera.Table():camera.Holder()),true));
        stage.Tick();
    }
    void Record() {
        int waiting=0;
        for (auto* node=stage.mWaiting.mNext;node!=&stage.mWaiting;node=node->mNext) ++waiting;
        std::printf("%d %d ",int(camera.mSet),waiting);
    }
    void Signal() { camera.tracking.complete.Set(true);stage.Tick(); }
    void Finish() {
        list.Remove(camera);
        Check(!vm.Run("assert(not GetCamera('WorldCamera') and not GetCamera('LongSecondaryCameraName'))","@camera"));
        Check(!lua_gettop(vm.Get()) && stage.mWaiting.Empty() && stage.mRunning.Empty());
    }
};
} // namespace camref
int main(int argc,char** argv) { return camref::Run<camref::Native>(argc,argv); }
