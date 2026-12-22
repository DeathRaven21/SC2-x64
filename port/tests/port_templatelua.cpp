#include "templategen_native.h"
#include "../src/moho/BuildTemplateLua.h"
#include "templatelua_fixture.h"
extern "C" {
#include <lua.h>
}

namespace templategen {
struct NativeLua : Native {
    LuaInitGroups groups;
    BuildTemplateBindings bindings{groups,view};
    NativeLua() {
        for (auto* form=groups.user.First();form;form=form->Next())
            std::printf("%s %s %s\n",form->Name(),form->Category(),form->Help());
        groups.user.Apply(ui.Get());
    }
    void Eval(const std::string& script) {
        Check(!ui.Run(script,"@fixture"));
        auto* L=ui.Get();
        Check(!lua_gettop(L));
        lua_getglobal(L,"result");
        std::printf(" [%s] ",lua_tostring(L,-1));
        lua_pop(L,1);
    }
    void Duplicates() {
        if (view.session) placement.GenerateFromSelection(orders);
        Show();
        if (view.session) placement.ClearTemplate();
        Show();
    }
};
} // namespace templategen
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return templategen::LuaTests<templategen::NativeLua>(argc>1?std::atoi(argv[1]):512);
}
