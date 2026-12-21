#include "DiskBootstrap.h"
#include "CommandLine.h"
#include "LuaTable.h"
#include "ScriptState.h"
#include "gpg/LuaChunk.h"
#include "gpg/Str.h"
#include <cstring>

namespace Moho {
namespace {

std::vector<std::wstring>& Protocols() {
    static std::vector<std::wstring> protocols;                                // 0x18cce3c
    return protocols;
}
std::vector<std::string>& Hooks() {
    static std::vector<std::string> hooks;                                     // 0x18ce190
    return hooks;
}

int GetFolder(lua_State* L) {                                                 // 0x50e440
    static const struct { const char* name; unsigned id; } folders[] = {         // 0x1531f80
        {"DESKTOP",0},{"PERSONAL",5},{"CSIDL_FAVORITES",6},{"CSIDL_STARTUP",7},
        {"CSIDL_RECENT",8},{"SENDTO",9},{"BITBUCKET",10},{"STARTMENU",11},
        {"MYDOCUMENTS",5},{"MYMUSIC",13},{"MYVIDEO",14},{"DESKTOPDIRECTORY",16},
        {"FONTS",20},{"TEMPLATES",21},{"COMMON_STARTMENU",22},{"COMMON_PROGRAMS",23},
        {"COMMON_STARTUP",24},{"COMMON_DESKTOPDIRECTORY",25},{"APPDATA",26},
        {"LOCAL_APPDATA",28},{"COMMON_FAVORITES",31},{"COMMON_APPDATA",35},
        {"PROGRAM_FILES",38},{"MYPICTURES",39},{"PROFILE",40},{"SYSTEMX86",41},
        {"PROGRAM_FILESX86",42},{"PROGRAM_FILES_COMMON",43},{"PROGRAM_FILES_COMMONX86",44},
        {"COMMON_TEMPLATES",45},{"COMMON_DOCUMENTS",46},{"COMMON_MUSIC",53},
        {"COMMON_PICTURES",54},{"COMMON_VIDEO",55}
    };
    auto* host = static_cast<DiskBootstrapServices*>(LuaBindingContext(L));
    auto* key = LuaArgument(L,1).ToString();
    if (!host || !host->folder || !key) return 0;
    for (auto& folder:folders) {
        if (std::strcmp(folder.name,key)) continue;
        auto text = gpg::STR_WideToUtf8(host->folder(folder.id).c_str());
        // The original checks the terminator at data()[size()] and always
        // adds a separator, even when the supplied path already ends in one.
        text += '\\';
        lua_pushstring(L,text.c_str());
        return 1;
    }
    return 0;
}

using Reader = gpg::MemBuffer<const char> (*)(const char*);
int Load(lua_State* L, const char* path, Reader read) {
    auto bytes = read ? read(path) : gpg::MemBuffer<const char>{};
    if (!bytes.mBegin) return LUA_ERRFILE;
    auto chunk = gpg::STR_Printf("@%s",path);
    return gpg::LoadLuaChunk(L,{bytes.mBegin,bytes.Size()},chunk.c_str());       // 0x501f30
}

bool Run(lua_State* L, const char* path, Reader read, const LuaReference* env) {
    LuaStack stack(L);
    bool ok = !Load(L,path,read);
    if (ok && env) {
        auto value = stack.PushReference(*env);
        ok = value.IsPresent() && lua_istable(L,-1) && lua_setfenv(L,-2);
    }
    if (ok) ok = lua_pcall(L,0,0,0)==0;
    stack.SetTop(stack.InitialTop());
    return ok;
}

// The loader VM has no access to host I/O unless these adapters are supplied.
// dofile returns all chunk results. io.dir yields the index and entry name.
int Include(lua_State* L) {
    auto* host = static_cast<DiskBootstrapServices*>(LuaBindingContext(L));
    auto* path = luaL_checkstring(L,1);
    lua_settop(L,1);
    int error = Load(L,path,host->include);
    if (error==LUA_ERRFILE) return luaL_error(L,"cannot open %s",path);
    if (error) return lua_error(L);
    lua_call(L,0,LUA_MULTRET);
    return lua_gettop(L)-1;
}
int Next(lua_State* L) {
    int index = int(lua_tointeger(L,lua_upvalueindex(2)))+1;
    lua_pushinteger(L,index);
    lua_pushvalue(L,-1);
    lua_replace(L,lua_upvalueindex(2));
    lua_rawgeti(L,lua_upvalueindex(1),index);
    return lua_isnil(L,-1) ? 0 : 2;
}
int Directory(lua_State* L) {
    auto* host = static_cast<DiskBootstrapServices*>(LuaBindingContext(L));
    auto* path = luaL_checkstring(L,1);
    lua_newtable(L);
    int index = 1;
    for (auto& match:host->directory(path)) {
        lua_pushstring(L,match.name.c_str());
        lua_rawseti(L,-2,index++);
    }
    lua_pushinteger(L,0);
    lua_pushcclosure(L,Next,2);
    return 1;
}

void Set(lua_State* L, const char* name, const std::string& text) {
    lua_pushstring(L,text.c_str());
    lua_setglobal(L,name);
}
LuaObject Get(lua_State* L, const char* name) {
    lua_getglobal(L,name);
    LuaObject object(L,-1);
    lua_pop(L,1);
    return object;
}
std::string String(const LuaObject& object) {
    if (!object.Push()) return {};
    auto L = object.State();
    auto text = lua_tostring(L,-1);
    std::string result = text ? text : "";
    lua_pop(L,1);
    return result;
}

bool ReadPaths(lua_State* L, const disk::Path& base, const char* name,
               DiskBootstrapServices& host, DiskMappings& paths) {
    auto file = disk::Complete(disk::Path(name),base).Normalized();
    RegisterLuaBindings(L,&DiskFolderBinding,1,&host);
    if (host.include) {
        const LuaBinding entry{"dofile","",Include};
        RegisterLuaBindings(L,&entry,1,&host);
    }
    if (host.directory) {
        lua_newtable(L);
        lua_pushlightuserdata(L,&host);
        lua_pushcclosure(L,Directory,1);
        lua_setfield(L,-2,"dir");
        lua_setglobal(L,"io");
    }
    Set(L,"LaunchDir",base.Windows());
    Set(L,"InitFileDir",file.Parent().Windows());
    if (!Run(L,file.Windows().c_str(),host.read,nullptr)) return false;
    auto path = Get(L,"path");
    if (!LuaIsTable(path)) return false;
    for (LuaTableIterator row(path); row; ++row) {
        auto mount = LuaRawField(row.Value(),"mountpoint");
        auto dir = LuaRawField(row.Value(),"dir");
        auto prefix = String(mount);
        paths.push_back({String(dir),std::move(prefix)});                       // 0x470b50
    }
    return true;
}

template<class F> void ForEach(lua_State* L, const char* key, F use) {
    auto table = Get(L,key);
    if (LuaIsTable(table))
        for (LuaTableIterator item(table); item; ++item) use(String(item.Value()).c_str());
}
} // namespace

const LuaBinding DiskFolderBinding = {                                         // 0x50e3e0
    "SHGetFolderPath","(name, create?) -- Interface to Win32 SHGetFolderPath api",GetFolder
};
std::vector<std::wstring> DISK_Protocols() { return Protocols(); }
const std::vector<std::string>& DISK_Hooks() { return Hooks(); }
void DISK_AddHook(const char* path) { Hooks().emplace_back(path); }

bool DISK_RunScript(lua_State* state, const char* path, const LuaReference* env) {
    return Run(state,path,DISK_ReadFile,env);
}

bool DISK_Initialize(std::string initFile, const char* launchDir, DiskBootstrapServices host) {
    std::vector<std::string> args;
    if (host.search.commandLine && host.search.commandLine->Find("/init",1,&args))
        initFile = args.front();
    disk::Path base(launchDir);
    ScriptState state;
    auto L = state.Get();
    DiskMappings paths;
    if (!ReadPaths(L,base,initFile.c_str(),host,paths)) return false;
    auto root = Get(L,"toc_root");
    if (!LuaIsNil(root)) DISK_LoadCatalog(String(root).c_str(),true);
    DISK_SetFileSystem(DISK_CreateFileSystem(paths,base.Generic().c_str(),host.search));
    ForEach(L,"hook",DISK_AddHook);
    ForEach(L,"protocols",[](const char* p) { Protocols().push_back(gpg::STR_Utf8ToWide(p)); });
    ForEach(L,"cachedFiles",DISK_RegisterPreload);
    return true;
}

bool DISK_Reload(const char* catalogDir, DiskBootstrapServices host) {
    auto base = DISK_LaunchDirectory(host.commandText ? host.commandText() : nullptr);
    ScriptState state;
    DiskMappings paths;
    if (!ReadPaths(state.Get(),disk::Path(base.c_str()),"GameDataPath.lua",host,paths)) return false;
    DISK_LoadCatalog(catalogDir,false);
    auto fs = DISK_GetFileSystem();
    if (!fs) return false;
    fs->Reset(paths,base.c_str());
    return true;
}

int DISK_RequestDelete(const char* path, DiskShellOperation operation) {
    auto files = gpg::STR_Utf8ToWide(path);
    files += L'\0';
    return operation(3,files.c_str(),0x454);
}

} // namespace Moho
