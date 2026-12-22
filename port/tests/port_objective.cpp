#include "objective_fixture.h"
#include "../src/moho/ObjectiveHud.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace objective {
using namespace Moho;
using namespace Moho::ui;
struct Native {
    LuaInitGroups groups;
    ScriptState vm;
    ObjectiveHud hud;
    explicit Native(U i) {
        hud.controller=i%7==3;
        hud.Register(groups);
        for (auto* form=groups.user.First();form;form=form->Next())
            if (!i) std::printf(" %s %s %s",form->Name(),form->Category(),form->Help());
        if (i&1) hud.Register(vm.Get());
        else groups.user.Apply(vm.Get());
    }
    void Run(const std::string& code) {
        if (vm.Run(code.c_str(),"@fixture")) {
            std::fprintf(stderr,"%s",lua_tostring(vm.Get(),-1));
            std::abort();
        }
        Check(!lua_gettop(vm.Get()));
    }
    std::string Value(const LuaObject& v) {
        auto* L=vm.Get();
        if (!v.Push()) return "nil";
        lua_setglobal(L,"v");
        Run(inspect);
        lua_getglobal(L,"result");
        std::string value=lua_tostring(L,-1);
        lua_pop(L,1);
        return value;
    }
    void Dump() {
        U mask=0;
        for (U i=0;i<4;++i) mask|=U(hud.dirty[i])<<(8*i);
        std::printf(" (%u/%u:%08x:%u)",U(hud.items.size()),U(hud.items.capacity()),mask,U(hud.added));
        for (auto& owned:hud.items) {
            auto& a=*owned;
            Item(a.tag,a.type,a.title,a.description,a.progress,a.actionImage,a.startTime,
                 a.timer,a.index,a.complete,a.extra);
            for (auto& [key,t]:a.targets) Target(key,t.name,t.type,t.tag,t.active,Value(t.value));
        }
        for (auto* p:hud.notifications) {
            U i=0;
            while (i<hud.items.size() && hud.items[i].get()!=p) ++i;
            Check(i<hud.items.size());
            std::printf(" +%u",i);
        }
        Check(!lua_gettop(vm.Get()));
    }
    ~Native() {
        hud.Clear();
        Check(hud.items.empty() && hud.notifications.empty());
    }
};
} // namespace objective
int main(int argc,char** argv) { return objective::Run<objective::Native>(argc,argv); }