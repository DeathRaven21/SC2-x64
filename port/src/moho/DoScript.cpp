#include "DoScript.h"
#include "DiskBootstrap.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include <cstring>
#include <exception>
#include <optional>
#include <utility>
extern "C" {
#include <lua.h>
#include <lauxlib.h>
}

namespace Moho {
namespace {
using Files = std::vector<std::string>;

// One Lua reader for a sequence of script chunks. The current mapping has
// to remain alive until the next read, including across a synthetic newline.
struct ScriptReader {
    const Files& files;
    unsigned index = 0;
    bool newline = false;
    bool first = true;
    gpg::MemBuffer<const char> data;
    std::exception_ptr exception;

    const char* Read(size_t* size) {                                           // 0x501f80
        if (newline) {
            newline = false;
            *size = 1;
            return "\n";
        }
        while (index<files.size()) {
            data = DISK_ReadFile(files[index++].c_str());
            if (!data.Size()) continue;
            newline = data.mEnd[-1]!='\n';
            const char* begin = data.mBegin;
            if (first && data.Size()>=3 && !std::memcmp(begin,"\xef\xbb\xbf",3)) begin += 3;
            first = false;
            *size = size_t(data.mEnd-begin);
            if (*size) return begin;
            newline = false;
            *size = 1;
            return "\n";
        }
        return nullptr;
    }
    static const char* Next(lua_State*,void* context,size_t* size) noexcept {  // 0x502150
        auto* reader = static_cast<ScriptReader*>(context);
        if (!reader) return nullptr;
        try {
            return reader->Read(size);
        } catch (...) {
            reader->exception = std::current_exception();
            return nullptr;
        }
    }
};

std::optional<std::string> Field(lua_State* L, const char* key) {
    lua_pushstring(L,key);
    lua_rawget(L,-2);
    auto text = lua_toboolean(L,-1) ? lua_tostring(L,-1) : nullptr;
    std::optional<std::string> result;
    if (text) result.emplace(text);
    lua_pop(L,1);
    return result;
}

Files Resolve(lua_State* L, CVirtualFileSystem& fs, const char* path) {         // 0x502440
    Files files;
    auto base = fs.Resolve(path);
    if (!base.empty()) files.push_back(std::move(base));
    auto append = [&](const std::string& key) {
        auto file = fs.Resolve(key.c_str());
        if (file.empty()) return false;
        gpg::LOG_Printf("Hooked %s with %s",path,key.c_str());
        files.push_back(std::move(file));
        return true;
    };
    for (auto& hook:DISK_Hooks()) append(hook+path);

    lua_getglobal(L,"__active_mods");
    if (lua_istable(L,-1)) {
        for (int i=1;;++i) {
            lua_rawgeti(L,-1,i);                                                // 0x50e1c0
            if (!lua_toboolean(L,-1)) {
                lua_pop(L,1);
                break;
            }
            if (lua_istable(L,-1)) {
                auto location = Field(L,"location");
                if (location && !append(*location+Field(L,"hookdir").value_or("/hook")+path)) {
                    auto shadow = fs.Resolve((*location+Field(L,"shadowdir").value_or("/shadow")+path).c_str());
                    if (!shadow.empty()) {
                        files.clear();
                        files.push_back(std::move(shadow));
                    }
                }
            }
            lua_pop(L,1);
        }
    }
    lua_pop(L,1);
    return files;
}

// A missing file list or a parser status alone is not an exception. When
// /uncompiled exists for the first file, every hook must have a counterpart.
enum class Result { Finished, RuntimeError, Exception };
Result ExecuteFiles(lua_State* L, CVirtualFileSystem& fs, Files files,
                    const LuaReference* environment) {
    if (files.empty()) return Result::Finished;                               // 0x503590
    if (files.size()>1) {
        for (size_t i=0;i<files.size();++i) {
            auto source = fs.Resolve(("/uncompiled"+fs.ToVirtual(files[i].c_str())).c_str());
            if (source.empty()) {
                if (i) return Result::Finished;
                break;
            }
            files[i] = std::move(source);
        }
    }

    auto name = gpg::STR_Printf("@%s",files.front().c_str());
    ScriptReader reader{files,0,false,true,{},{}};
    auto status = lua_load(L,ScriptReader::Next,&reader,name.c_str());
    if (reader.exception) std::rethrow_exception(reader.exception);
    if (status) return Result::Finished;
    if (environment) {
        if (environment->State()!=L || !environment->Push() || !lua_istable(L,-1) ||
            !lua_setfenv(L,-2)) {
            lua_pushliteral(L,"invalid script environment");
            return Result::RuntimeError;
        }
    }
    // LuaPlus unwinds through its C++ frames. Catch a Lua 5.1 error here
    // before letting the caller propagate it across any native objects.
    return lua_pcall(L,0,0,0) ? Result::RuntimeError : Result::Finished;
}

Result Execute(lua_State* L, const char* path, const LuaReference* environment) {
    auto* fs = DISK_GetFileSystem();
    if (!fs) return Result::Finished;
    return ExecuteFiles(L,*fs,Resolve(L,*fs,path),environment);
}

template<class Run> Result Protected(lua_State* L, Run&& run) {
    const int top = lua_gettop(L);
    Result status;
    try {
        status = run();
    } catch (const std::exception&) {
        // Includes XBackgroundTaskAborted. Both original handlers restore
        // the same stack height and report failure.
        status = Result::Exception;
    }
    lua_settop(L,top);
    return status;
}

Result Protected(lua_State* L, const char* path, const LuaReference* environment) {
    return Protected(L,[&]{return Execute(L,path,environment);});
}

const char* Check(lua_State* L) {
    lua_settop(L,2);
    if (!lua_isstring(L,1)) luaL_typerror(L,1,"string");                      // 0x50e350
    if (!lua_isnil(L,2) && !lua_istable(L,2)) luaL_typerror(L,2,"table");      // 0x50e160
    return lua_tostring(L,1);
}
int Script(lua_State* L) {                                                     // 0x5031b0
    auto name = Check(L);
    try {
        std::optional<LuaReference> env;
        if (lua_istable(L,2)) env.emplace(L,2);
        if (Execute(L,name,env ? &*env : nullptr)==Result::Finished) return 0;
    } catch (const std::exception& e) {
        lua_pushstring(L,e.what());
    }
    return lua_error(L);
}
int Conditional(lua_State* L) {                                                // 0x5033b0
    auto name = Check(L);
    auto* fs = DISK_GetFileSystem();
    Result status = Result::Exception;
    try {
        if (fs && !fs->Resolve(name).empty()) {
            std::optional<LuaReference> env;
            if (lua_istable(L,2)) env.emplace(L,2);
            status = Protected(L,name,env ? &*env : nullptr);
        }
    } catch (const std::exception&) {}
    if (status==Result::RuntimeError) {
        // The 0x503090 stack cleanup runs during the LuaPlus long jump.
        // An enclosing pcall receives nil in place of the discarded error.
        lua_pushnil(L);
        return lua_error(L);
    }
    lua_pushboolean(L,status==Result::Finished);
    return 1;
}
constexpr char help[] =
    "doscript(script, [env]) -- run another script. The environment table, if given, "
    "will be used for the script's global variables.";
} // namespace

bool DoScript(lua_State* L, const char* path, const LuaReference* environment) {
    return Protected(L,path,environment)==Result::Finished;
}
bool DoScriptFiles(lua_State* L,CVirtualFileSystem& fs,std::vector<std::string> names,
                   const LuaReference* environment) {
    return Protected(L,[&]{return ExecuteFiles(L,fs,std::move(names),environment);})==Result::Finished;
}
const LuaBinding DoScriptBindings[2] = {
    {"doscript",help,Script},{"doscriptConditional",help,Conditional}
};
void RegisterDoScript(lua_State* L) { RegisterLuaBindings(L,DoScriptBindings,2,nullptr); }

} // namespace Moho
