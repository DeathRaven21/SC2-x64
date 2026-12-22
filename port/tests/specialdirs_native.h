#pragma once
#include "specialdirs_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/SpecialDirectories.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace specialdirs {
using namespace Moho;
struct Environment : UserDirectories {
    ScriptState state;
    const Trial* sample=nullptr;
    SpecialDirectories paths{*this,[this](const std::string& key) {
        Check(key=="DLCEnabled");
        std::putchar('q');
        auto* L=state.Get();
        lua_getglobal(L,"enabled");
        LuaObject value(L,-1);
        lua_pop(L,1);
        return value;
    }};
    Environment() {
        SPECIAL_RegisterFileType();
        SPECIAL_RegisterFileType();
        auto* t=static_cast<gpg::REnumType*>(bptest::Describe<ESpecialFileType>());
        Check(t->IsEnumType()==t);
        std::printf("%s",t->mPrefix);
        for (auto& e:t->mEnums) std::printf(" %d=%s",e.mValue,e.mName);
        std::putchar('\n');
    }
    bool Documents(std::wstring& out) const override { return sample->Documents(out); }
    void Create(const std::wstring& path) const override { sample->Create(path); }
    void Setup(const Trial& t) {
        sample=&t;
        paths.dlcAvailable=t.Available();
        Check(!state.Run(t.Setup().c_str(),"@specialdirs"));
    }
};
} // namespace specialdirs