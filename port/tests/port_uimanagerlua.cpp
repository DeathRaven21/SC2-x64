#include "../src/moho/UIManager.h"
#include "../src/moho/UIManagerLua.h"
#include "../src/moho/ScriptState.h"
#include "uimanagerlua_fixture.h"
extern "C" {
#include <lua.h>
}

namespace uimanagerlua {
using namespace Moho;
struct Native : UIEventPump {
    Trial* t=nullptr;
    LuaInitGroups groups;
    UIManagerBindings forms{groups,*this};
    ScriptState vm;
    UIWindow* windows=nullptr;
    Native() {
        for (auto* f=groups.user.First();f;f=f->Next())
            std::printf("%s %s %s\n",f->Name(),f->Category(),f->Help());
        groups.user.Apply(vm.Get());
    }
    void Show() {
        for (U j=0;j<t->heads;++j) {
            std::putchar('[');
            for (auto h:windows[j].Handlers()) std::putchar('0'+int(h.kind));
            std::putchar(']');
        }
    }
    bool Pending() override { Show();return t->Pending(); }
    void Dispatch() override {
        ++t->step;
        if (t->Change()) windows[t->i%t->heads].Push({UIWindow::Handler::Keys});
    }
    void Test(Trial& trial) {
        t=&trial;
        UIWindow current[8];
        windows=current;
        auto* m=t->Live()?&CUIManager::Get():nullptr;
        if (m) {
            for (U j=0;j<t->heads;++j) {
                auto& w=windows[j];
                m->AddWindow(&w,nullptr);
                w.Pop();
                for (U p=0;p<t->Initial(j);++p)
                    w.Push({UIWindow::Handler::Kind(1+p%2)});
            }
        }
        auto* L=vm.Get();
        if (t->i==1) RegisterUIManagerLua(L,*this);
        Check(!vm.Run(t->Script(),"@fixture") && !lua_gettop(L));
        lua_getglobal(L,"result");
        std::printf("%s ",lua_tostring(L,-1));
        lua_pop(L,1);
        if (m) {
            std::printf("%s ",m->CursorShader().c_str());
            Show();
            CUIManager::Destroy();
        }
    }
};
} // namespace uimanagerlua
int main(int argc,char** argv) { return uimanagerlua::Cases<uimanagerlua::Native>(argc,argv); }