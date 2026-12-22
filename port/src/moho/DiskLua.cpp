#include "DiskLua.h"
#include "Disk.h"
#include "Path.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {

const char* Argument(lua_State* state,int i) {
    const char* text = LuaArgument(state,i).ToString();
    return text ? text : "";
}

int FindFiles(lua_State* state) {                                               // 0x46fea0
    auto* fs = DISK_GetFileSystem();
    auto pattern = Argument(state,2);
    auto root = Argument(state,1);
    auto names = fs ? fs->List(root,pattern,true) : std::vector<std::string>{};
    lua_newtable(state);
    int index = 1;
    for (auto& name:names) {
        lua_pushstring(state,name.c_str());
        lua_rawseti(state,-2,index++);
    }
    return 1;
}

int GetFileInfo(lua_State* state) {                                             // 0x4700c0
    auto name = Argument(state,1);
    gpg::LogContext log(gpg::STR_Printf("DiskGetFileInfo(%s)",name).c_str());
    auto* fs = DISK_GetFileSystem();
    DiskFileInfo info{};
    if (!fs || !fs->GetInfo(name,&info)) {
        lua_pushboolean(state,0);
        return 1;
    }
    return disk::PushFileInfo(state,info);
}

int ToLocal(lua_State* state) {                                                 // 0x470560
    auto* fs = DISK_GetFileSystem();
    auto path = fs ? fs->ToVirtual(Argument(state,1)) : std::string();
    lua_pushstring(state,path.c_str());
    return 1;
}
int Basename(lua_State* state) {                                                // 0x470680
    auto path = PATH_FileName(Argument(state,1),LuaArgument(state,2).ToBoolean());
    lua_pushstring(state,path.c_str());
    return 1;
}
int Dirname(lua_State* state) {                                                 // 0x4707a0
    auto path = PATH_Directory(Argument(state,1),false);
    lua_pushstring(state,path.c_str());
    return 1;
}
int Collapse(lua_State* state) {                                                // 0x4708a0
    bool resolved = false;
    auto path = PATH_Normalize(Argument(state,1),&resolved);
    lua_pushstring(state,path.c_str());
    lua_pushboolean(state,resolved);
    return 2;
}
} // namespace

int disk::PushFileInfo(lua_State* state,const DiskFileInfo& info,WriteTime convert) {
    lua_newtable(state);
    lua_newtable(state);                                                       // 0x470a00
    lua_pushvalue(state,-1);
    lua_setfield(state,-3,"Flags");
    lua_pushboolean(state,info.flags&1);
    lua_setfield(state,-2,"IsFolder");
    lua_pushboolean(state,(info.flags>>1)&1);
    lua_setfield(state,-2,"ReadOnly");
    lua_pushnumber(state,static_cast<lua_Number>(int32_t(info.size)));
    lua_setfield(state,-2,"SizeBytes");
    auto stamp = gpg::STR_Printf("%016llx",static_cast<unsigned long long>(info.fileTime));
    lua_pushstring(state,stamp.c_str());
    lua_setfield(state,-2,"TimeStamp");
    lua_newtable(state);
    auto date = convert(info.fileTime);
    static const char* const parts[]{"year","month","mday","wday","hour","minute","second"};
    for (unsigned i=0; i<date.size(); ++i) {
        lua_pushnumber(state,lua_Number(date[i]));
        lua_setfield(state,-2,parts[i]);
    }
    lua_setfield(state,-2,"WriteTime");
    return 1;
}

const LuaBinding DiskBindings[6] = {
    {"DiskFindFiles","files = DiskFindFiles(directory, pattern)\nreturns a list of files in a directory",FindFiles},
    {"DiskGetFileInfo","info = DiskGetFileInfo(filename)\nreturns a table describing the given file, or false if the file doesn't exist.\n"
                       "    info.IsFolder -- true if the filename refers to a folder\n"
                       "    info.IsReadOnly -- true if file is read-only\n"
                       "    info.SizeBytes -- size of file in bytes\n"
                       "    info.LastWriteTime -- timestamp of last write to file",GetFileInfo},
    {"DiskToLocal","localPath = DiskToLocal(SysOrLocalPath)\nConverts a system path to a local path. Leaves\npath alone if already local.",ToLocal},
    {"Basename","base = Basename(fullPath,stripExtension?) -- return the last component of a path",Basename},
    {"Dirname","base = Dirname(fullPath) -- return a path with trailing filename removed",Dirname},
    {"FileCollapsePath","path = FileCollapsePath(fullPath) -- collapse out any intermediate /./ or /../ directory names from a path",Collapse}
};

void DISK_RegisterLua(lua_State* state) {
    RegisterLuaBindings(state,DiskBindings,6,nullptr);
}
} // namespace Moho
