#pragma once
#include "saveloadfiles_fixture.h"
#include "../src/moho/SaveLoadFiles.h"
#include "../src/moho/ScriptState.h"
#include "gpg/Str.h"
extern "C" {
#include <lua.h>
}

namespace saveloadfiles {
using namespace Moho;
struct Directories : UserDirectories {
    bool Documents(std::wstring&) const override { return false; }
    void Create(const std::wstring& path) const override { Check(path==L"savegames\\"); }
};

// Synthetic device order. Some returned files deliberately have a mismatching
// suffix, independent of the filter passed by the caller.
struct Search : SpecialFileSearch {
    Index::iterator entry;
    std::size_t file=0;
    void Get(Entry& out,bool dir) {
        auto& name=dir?entry->first:entry->second[file];
        out={dir,gpg::STR_Utf8ToWide(name.c_str())};
    }
    Handle First(const wchar_t* pattern,Entry& out) override {
        auto name=gpg::STR_WideToUtf8(pattern);
        if (name==std::string(root)+"*") {
            entry=rows.begin();
            if (entry==rows.end()) return invalid;
            Get(out,true);
            return 1;
        }
        Check(name==root+entry->first+"\\*."+Suffix());
        file=0;
        Get(out,false);
        return 2;
    }
    bool Next(Handle h,Entry& out) override {
        if (h==1?++entry==rows.end():++file==entry->second.size()) return false;
        Get(out,h==1);
        return true;
    }
    unsigned LastError() override { return 18; }
    void Close(Handle) override {}
};
inline bool Info(const char* name,DiskFileInfo& out) { return Attributes(name,out.fileTime); }
inline std::optional<std::string> Owner() {
    if (SignedIn()) return Account();
    return std::nullopt;
}
struct NativeServices {
    ScriptState state;
    Directories directories;
    SpecialDirectories paths{directories,[this](const std::string& key) {
        Check(key=="DLCEnabled");
        auto* L=state.Get();
        lua_pushboolean(L,DLC());
        LuaObject value(L,-1);
        lua_pop(L,1);
        return value;
    },true};
    Search search;
    SpecialFileServices host{paths,search,Info,Local};
    GameDateTime::Source clock{Now,Sample};
    SaveLoadFiles files{state.Get(),host,Owner};
    NativeServices() {
        files.clock=&clock;
        Check(!state.Run("function import() return {GetCurrentProfile=function() return {Name=profile} end} end",
                         "@profile"));
    }
    void Begin() {
        auto* L=state.Get();
        Check(!lua_gettop(L));
        lua_pushstring(L,Profile());
        lua_setglobal(L,"profile");
    }
};
} // namespace saveloadfiles
