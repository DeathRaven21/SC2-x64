#include "mauiframe_native.h"
#include "shape_batch.h"
#include "../src/moho/UIManagerPointer.h"
#include "../src/moho/UIConsole.h"
#include "../src/moho/UIState.h"
#include "../src/moho/SimConsoleCommands.h"
#include "uimanagerhit_fixture.h"

namespace mauitest {
struct HighlightTarget : shapes::Session {
    void SetTexture(const BatchTextureCache::SolidPtr& texture) {
        std::printf("color %08x ",texture->Color());
    }
};
struct Native : FrameRoot {
    Console registry;
    SimConsoleContext view;
    UIConsole console{registry,view};
    UIState state{console,registry,vm.Get()};
    UIWindow windows[2];
    HitTrial* sample=nullptr;
    CUIManager& m=CUIManager::Get();
    UIManagerPointer pointer{m,[this] {
        int x,y;
        sample->Mouse(x,y);
        return std::make_pair(x,y);
    }};
    HighlightTarget target;
    Native() {
        Run(hitSetup);
        for (U i=0;i<2;++i) {
            windows[i].clientSize=[this,i] {
                int w=100,h=90;
                if (sample) sample->Size(i,w,h);
                return std::make_pair(w,h);
            };
            windows[i].toClient=[this,i](int& x,int& y) { sample->Translate(i,x,y); };
            Check(m.AddWindow(&windows[i],nullptr)==int(i));
        }
        Check(m.Reset(vm.Get(),state));
        for (U i=0;i<2;++i) m.RebuildDrawOrder(i);
        MauiMouseEvent event{MauiMouseMessage::Motion,-1,-1};
        m.Frame(1)->Input().HandleMouse(event,{});
        Check(MauiFrameInput::HoveredControl()==m.Frame(1));
        console.dumpUnderCursor=[this] { pointer.Dump(); };
    }
    ~Native() { CUIManager::Destroy(); }
    void Test(HitTrial& t) {
        sample=&t;
        UIManagerPointer::Hit hit{73,-8,-9,m.Frame(1)};
        pointer.Pick(hit);
        U id=0;
        if (hit.control) {
            if (hit.head==73) { Check(hit.control==m.Frame(1));id=9; }
            else {
                Check(hit.head<2);
                id=hit.control==m.Frame(hit.head)?1:2;
                if (id==2) Check(hit.control==m.Frame(hit.head)->mChildren[0]);
            }
        }
        t.Report(hit.head,hit.x,hit.y,id);
        pointer.Draw(target);
        target.Flush();
        if (t.Log()) {
            dump=true;
            registry.Execute("UI_DumpControlsUnderCursor");
            registry.Execute("UI_DumpControls");
            registry.Execute("ShowStats input");
            registry.Execute("UI_Lua emit('ok')");
            std::printf("[%s]",Result().c_str());
            Run("result=''");
            dump=false;
        }
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    mauitest::Sink sink;
    gpg::GetLogBuffer()->AddTarget(&sink);
    return mauitest::HitCases<mauitest::Native>(argc,argv);
}