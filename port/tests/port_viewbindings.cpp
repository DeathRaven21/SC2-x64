#include "viewowner_native.h"
#include "viewbindings_fixture.h"
#include "../src/moho/MauiControlLua.h"
#include "../src/moho/UIWorldViewLua.h"

namespace viewbindings {
using namespace Moho;
struct Native : Probe {
    UserUnit actor;
    MauiControlLua controls{vm.Get()};
    Native() {
        UserUnit::RegisterReflection();
        Run("actor={}");
        Check(actor.Attach(Global("actor")));
        MAUI_RegisterWorldViewMethods(vm.Get(),host);
        host.command=[](const char* s) { std::printf(" [%s]",s); };
    }
    void Create(Plan p) {
        plan=p;
        services.controller=p.Pad();
        WorldViewSettings::defaultMiniLOD=p.LOD();
        top->SetTargetHead(p.Head());
        host.current.hoveredCommand=p.n&8?~0u:p.n;
        Run(("i="+std::to_string(p.n)).c_str());
    }
    void ClearHit() {
        host.current.valid=false;
        host.current.hoveredCommand=plan.n&8?~0u:plan.n;
    }
    void Camera() {
        Check(top->mChildren.size()==1);
        auto* child=dynamic_cast<CUIWorldView*>(top->mChildren.front());
        Check(child);
        auto& eye=child->CurrentCamera().View();
        eye.SetFPS(4.f/3.f);
        eye.SetLookAt({71,43,89},{64,0,64},{0,1,0});
        eye.SetViewport({21.25f,19},{640,480});
        Target t(plan.n);
        actor.mPosition=t.position;
        child->input.selection.bounds=[this,t](const UserUnit& unit,draw::Box3f& box) {
            Check(&unit==&actor);
            box={t.box,{{1,0,0},{0,1,0},{0,0,1}},{2,2,2}};
            return t.visual;
        };
    }
    void Trace() {
        Check(top->mChildren.size()==1);
        auto* child=dynamic_cast<CUIWorldView*>(top->mChildren.front());
        Check(child && !lua_gettop(vm.Get()));
        auto own=controls.Release(*child);
        view.reset(static_cast<CUIWorldView*>(own.release()));
        Check(view.get()==child);
        std::printf(" %s",Result().c_str());
        for (auto* name:{"sx","sy","wx","wy","wz"}) {
            lua_getglobal(vm.Get(),name);
            Check(lua_isnumber(vm.Get(),-1));
            Print(float(lua_tonumber(vm.Get(),-1)));
            lua_pop(vm.Get(),1);
        }
        auto& camera=view->CurrentCamera();
        Print(camera.pointer.x);Print(camera.pointer.y);
        Print(camera.TargetDistance());Print(camera.lastWheel);
        Print(U(camera.IsDestroyed()));
        Probe::Trace();
        bool bit=(plan.n>>2)&1;
        view->input.canConvert=bit;
        view->SetHighlightEnabled(bit);
        view->EnableResourceRendering(!bit);
        view->SetMFDMovieIsPlaying(bit);
        view->pad.disabled=false;
        Print(U(view->IsSimEnding()));
        view->SetSimIsEnding();
        Print(U(view->IsSimEnding()));Print(U(camera.IsDestroyed()));
        Print(U(view->ShowConvertToPatrolCursor()));Print(U(view->IsResourceRenderingEnabled()));
        Print(U(view->cursor.allowTargets));Print(U(view->moviePlaying));
    }
};
} // namespace viewbindings

int main(int argc,char** argv) {
    viewbindings::Native probe;
    viewbindings::RunTest(probe,argc>1?std::atoi(argv[1]):1024);
}
