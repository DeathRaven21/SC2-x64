#include "overlaylua_fixture.h"
#include "../src/moho/RangeOverlayLua.h"
#include "../src/moho/RangeRenderer.h"
#include "../src/moho/CategoryLua.h"
#include "../src/moho/ScriptState.h"
#include "gpg/Archive.h"
extern "C" {
#include <lua.h>
}

namespace overlaytest {
using namespace Moho;
struct Native {
    RangeRenderer renderer;
    RangeOverlaySession session{{},&renderer};
    LuaInitGroups groups;
    CategoryLuaBindings category{groups};
    RangeOverlayLuaBindings entries{groups,&session};
    ScriptState vm;
    Native() {
        gpg::SER_RunHelpers();
        groups.core.Apply(vm.Get());
        Check(lua_gettop(vm.Get())==1);
        lua_pop(vm.Get(),1);
        for (auto* p=groups.user.First();p;p=p->Next())
            std::printf("%s %s %s\n",p->Name(),p->Category(),p->Help());
    }
    void Apply(bool active) {
        if (!active) RegisterRangeOverlayBindings(vm.Get(),nullptr);
        else groups.user.Apply(vm.Get());
        Check(!lua_gettop(vm.Get()));
    }
    void Category(const std::vector<U>& ordinals) {
        EntityCategory value;
        for (auto ordinal:ordinals) value.mSet.Add(ordinal);
        auto copy=MakeLuaCategory(vm.Get(),value);
        Check(copy.Push());
        lua_setglobal(vm.Get(),"units");
    }
    void Script(const char* text) {
        if (vm.Run(text,"@overlay")) {
            std::fprintf(stderr,"%s\n",lua_tostring(vm.Get(),-1));
            std::abort();
        }
        Check(!lua_gettop(vm.Get()));
    }
    void Show() {
        for (const auto& name:session.names) std::printf("[%s]",name.c_str());
        renderer.SetActive(session.names);
        Print(U(renderer.active.size()));
        for (const auto& filter:renderer.active) {
            std::printf("[%s]",filter.name.c_str());
            const auto& set=filter.categories.mSet;
            Print(set.mFirstWord);
            for (auto word:set.mWords) Print(word);
            for (auto color:{filter.normal,filter.selected,filter.rollover})
                for (int i=0;i<4;++i) Print(color[i]);
            Print(filter.inner.x);Print(filter.inner.y);
            Print(filter.outer.x);Print(filter.outer.y);
            Print(U(filter.cutout));
        }
    }
};
} // namespace overlaytest

int main(int argc,char** argv) { return overlaytest::Run<overlaytest::Native>(argc,argv); }
