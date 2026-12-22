#include "mauicontrol_native.h"
#include "viewtracking_fixture.h"
#include "../src/moho/WorldViewTracking.h"
#include "../src/moho/UIControl.h"

namespace mauitest {
using namespace Moho;
struct Native : maui64::State {
    WorldViewTracking& listener=WorldViewTracking::Get();
    CameraImpl first{256,256},second{256,256};
    ui::Control root,child,leaf;
    CameraImpl& Camera(U id) { return id?second:first; }
    Native() {
        root.AddChild(&child);
        child.AddChild(&leaf);
        listener.indicator=&root;
        listener.Attach(first,vm.Get());
        Run("function import() return {OnTrackUnit=function() error('failure') end} end");
        first.tracking.changes.Notify({"WorldCamera",false});
        Check(root.visible && child.visible && leaf.visible && !lua_gettop(vm.Get()));
        Run("function import() error('failure') end");
        first.tracking.changes.Notify({"WorldCamera",false});
        Check(root.visible && child.visible && leaf.visible && !lua_gettop(vm.Get()));
        listener.Reset();
        Run(trackScript);
    }
    ~Native() { listener.Reset(); }
    void Begin(U i) {
        Run("result=''");
        listener.indicator=i%8 && i%7?&root:nullptr;
        root.visible=i&4;child.visible=i&8;leaf.visible=i&16;
    }
    void Attach(U id) { listener.Attach(Camera(id),vm.Get()); }
    void Notify(U id,const char* name,bool value) {
        Camera(id).tracking.changes.Notify({name,value});
    }
    void Stop(U id) {
        Camera(id).mode=2;
        Camera(id).StopTracking();
    }
    void Show() {
        int active=-1;
        for (U i=0;i<2;++i) {
            auto& changes=Camera(i).tracking.changes;
            if (auto* entry=changes.First()) {
                Check(active==-1 && entry==&listener && !changes.Next(*entry));
                active=int(i);
            }
        }
        Status(active,root.visible,child.visible,leaf.visible);
    }
    void Detach(U) { listener.Reset(); }
    void Finish() {
        Check(!lua_gettop(vm.Get()));
        std::printf(" %s",Result().c_str());
    }
};
} // namespace mauitest
int main(int argc,char** argv) { return mauitest::TrackingCases<mauitest::Native>(argc,argv); }
