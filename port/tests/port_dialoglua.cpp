#include "uidialog_native.h"
#include "dialoglua_fixture.h"
#include "../src/moho/UIDialogLua.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace dialoglua {
using namespace Moho;
struct Native : uidialog::Native {
    UIDialogLua context{dialog,[]{ std::printf(" exit"); },[]{ std::printf(" restart"); },
                               []{ std::printf(" summary"); }};
    LuaInitGroups groups;
    UIDialogBindings binding{groups,context};
    ScriptState vm;
    explicit Native(uidialog::Case t) : uidialog::Native(t) {}
    void Run(U i,const std::string& code) {
        auto* L=vm.Get();
        auto* form=groups.user.First();
        for (int j=0;j<3;++j) {
            Check(form!=nullptr);
            if (!i) std::printf(" %s %s %s",form->Name(),form->Category(),form->Help());
            form=form->Next();
        }
        Check(!form);
        if (i&1) context.Register(L);
        else groups.user.Apply(L);
        Initialize();
        auto execute=[&](const std::string& source) {
            Check(!vm.Run(source.c_str(),"@dialog") && !lua_gettop(L));
            lua_getglobal(L,"result");
            std::printf(" %s",lua_tostring(L,-1));
            lua_pop(L,1);
            Dump();
        };
        execute(code);
        Press(0);Press(1);Press(2);
        execute(Message(i));
        execute(Hide(i));
        execute(Message(i+1));
        dialog.SetVisible(false);
        Dump();
        Shutdown();
    }
};
} // namespace dialoglua
int main(int argc,char** argv) { return dialoglua::Run<dialoglua::Native>(argc,argv); }
