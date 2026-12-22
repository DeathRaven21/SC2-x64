#include "../src/moho/UIManager.h"
#include "../src/moho/D3DResources.h"
#include "../src/moho/MauiCursor.h"
#include "../src/moho/ScriptState.h"
#include "uimanager_fixture.h"
extern "C" {
#include <lua.h>
}

namespace uimanager {
using namespace Moho;
struct Resources final : ID3DDeviceResources {
    CursorSheet LoadTexture(const char*,ResourceWatcher*,bool) override { std::abort(); }
    CursorSheet LoadCachedTexture(const char*,ResourceWatcher*,bool) override { std::abort(); }
};
struct Native {
    Resources resources;
    ScriptState vm;
    MauiCursorHost host{resources};
    std::unique_ptr<CMauiCursor> cursors[3];
    UIWindow windows[12];
    CUIManager *m;
    std::unique_ptr<IUIManager> other;
    Native() {
        Check(!CUIManager::Current());
        m=&CUIManager::Get();
        Check(m==CUIManager::Current() && m==&CUIManager::Get());
        Check(!m->State() && !m->HasFrames() && m->Frames().capacity()==2);
        Check(m->CursorShader()=="TAlphaBlendLinearSampleNoDepth" && !m->Cursor());
        Check(!m->SkipInterface() && m->ControlsAlpha()==1 && m->Elapsed()==0);
        Check(m->UseNewUI() && m->UseNewFrontend());
        other=std::make_unique<CUIManager>();
        for (U i:{1u,2u}) {
            lua_newtable(vm.Get());
            cursors[i]=std::make_unique<CMauiCursor>(host,LuaObject(vm.Get(),-1),false);
            lua_pop(vm.Get(),1);
        }
    }
    void Set(const Trial& t) {
        m->SetCursorShader(t.shader.c_str());
        m->SetControlsAlpha(floats::FromBits(t.alpha));
        m->SetMousePosition(floats::FromBits(t.x),floats::FromBits(t.y));
        m->SetSkipInterface(t.n&1);
        Change(1);
    }
    void Change(U i) { m->SetCursor(cursors[i].get()); }
    void SetOther(U i) { other->SetCursor(cursors[i].get()); }
    U Index(CMauiCursor* c) const {
        for (U i=0;i<3;++i) if (c==cursors[i].get()) return i;
        std::abort();
    }
    void Sample(const Trial& t) {
        U links=0;
        for (U i:{1u,2u}) {
            auto* h=&cursors[i]->mWeakHead;
            for (auto* p=*h;p;p=p->mNext) {
                Check(p->mOwner==h);
                links+=i;
            }
        }
        const auto position=m->MousePosition();
        t.Print(Index(m->Cursor())+10*Index(other->Cursor()),m->CursorShader().c_str(),
                floats::Bits(m->ControlsAlpha()),floats::Bits(position.x),floats::Bits(position.y),
                m->SkipInterface(),links);
    }
    void Windows(const Trial& t) {
        Check(m->AddWindow(nullptr,&windows[0])==-1);
        for (U i=0;i<t.windows;++i) {
            auto* parent=i%3 ? &windows[i+1]:nullptr;
            Check(m->AddWindow(&windows[i],parent)==int(i));
            Check(m->Clients()[i]==&windows[i] && m->Parents()[i]==parent);
            auto& handlers=windows[i].Handlers();
            Check(handlers.size()==1 && handlers[0].kind==UIWindow::Handler::Keys);
            std::printf("%zu/%zu ",m->Clients().capacity(),m->Parents().capacity());
        }
        if (t.n%3!=1) {
            m->Shutdown();
            Check(!m->Clients().size() && m->Clients().capacity()==2 && m->Parents().capacity()==2);
            for (auto& w:windows) Check(w.Handlers().empty());
        }
    }
    void Insert(const Trial& t) {
        CUIManager::Windows v;
        UIWindow* range[20];
        for (U i=0;i<20;++i) range[i]=windows+(i+7)%12;
        for (U i=0;i<t.start;++i) v.InsertRange(v.end(),range+i,range+i+1);
        v.InsertRange(v.begin()+t.at,range,range+t.count);
        std::printf("%zu/%zu ",v.size(),v.capacity());
        for (auto* p:v) std::printf("%td,",p-windows);
        v.ResetStorage();
        Check(v.capacity()==2 && !v.size());
    }
    void Close(bool first) {
        if (first) other.reset();
        CUIManager::Destroy();
        CUIManager::Destroy();
        Check(!CUIManager::Current());
        other.reset();
        for (auto& w:windows) Check(w.Handlers().empty());
        for (U i:{1u,2u}) Check(!cursors[i]->mWeakHead);
    }
};
} // namespace uimanager
int main(int argc,char** argv) { return uimanager::Run<uimanager::Native>(argc,argv); }