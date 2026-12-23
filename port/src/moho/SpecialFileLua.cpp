#include "SpecialFileLua.h"
#include "SpecialFileIndex.h"
#include "DiskInternals.h"
#include "Localization.h"
#include "Path.h"
#include "gpg/Str.h"
#include "gpg/Log.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
SpecialFileServices& Host(lua_State* L) {
    return *static_cast<SpecialFileServices*>(LuaBindingContext(L));
}
const char* Argument(lua_State* L,int index) {
    const char* s=LuaArgument(L,index).ToString();
    return s?s:"";
}
ESpecialFileType FileType(lua_State* L,int index) {
    ESpecialFileType type=ESpecialFileType(-1);
    SPECIAL_ParseFileType(Argument(L,index),type);
    return type;
}
struct Location {
    std::string directory,extension;
};
Location Locate(lua_State* L,ESpecialFileType type,bool screenshot) {
    auto& paths=Host(L).paths;
    switch (int(type)) {
    case SFT_SaveGame:
    case SFT_CampaignSave: return {paths.SaveGames(L),paths.SaveExtension(type==SFT_CampaignSave)};
    case SFT_Replay: return {paths.Replays(L),paths.ReplayExtension()};
    case 2: if (screenshot) return {paths.directories.Screenshots(L),"bmp"};
    }
    return {};
}

template<class Visit>
void Search(SpecialFileSearch& search,const std::string& pattern,
            SpecialFileSearch::Entry& entry,Visit visit) {
    auto handle=search.First(gpg::STR_Utf8ToWide(pattern.c_str()).c_str(),entry);
    struct Close {
        SpecialFileSearch& search;
        SpecialFileSearch::Handle handle;
        ~Close() { search.Close(handle); }
    } closer{search,handle};
    if (handle==SpecialFileSearch::invalid) return;
    do {
        visit();
    } while (search.Next(handle,entry) || search.LastError()!=18);
}

} // namespace

void FindSpecialFiles(SpecialFileServices& host,const std::string& root,const std::string& extension,
                      SpecialFileIndex& files) { // 0xacc2c0
    host.paths.directories.Create(gpg::STR_Utf8ToWide(root.c_str()));
    SpecialFileSearch::Entry entry;
    Search(host.search,root+"*",entry,[&] {
        if (!entry.directory) return;
        auto profile=gpg::STR_WideToUtf8(entry.name.c_str());
        Search(host.search,root+profile+"\\*."+extension,entry,[&] {
            AddSpecialFile(files,profile,gpg::STR_WideToUtf8(entry.name.c_str()));
        });
    });
}

namespace {
int GetSpecialFiles(lua_State* L) {                                            // 0xa43200
    auto location=Locate(L,FileType(L,1),false);
    SpecialFileIndex files;
    lua_newtable(L);
    FindSpecialFiles(Host(L),location.directory,location.extension,files);
    for (auto& row:files) {
        lua_createtable(L,int(row.second.size()),0);
        int n=0;
        for (auto& name:row.second) {
            auto base=PATH_FileName(name.c_str(),true);
            lua_pushstring(L,base.c_str());
            lua_rawseti(L,-2,++n);
        }
        lua_setfield(L,-2,row.first.c_str());
    }
    lua_newtable(L);
    lua_pushvalue(L,-2);
    lua_setfield(L,-2,"files");
    lua_pushstring(L,location.directory.c_str());
    lua_setfield(L,-2,"directory");
    lua_pushstring(L,location.extension.c_str());
    lua_setfield(L,-2,"extension");
    return 1;
}

int GetSpecialFilePath(lua_State* L) {                                         // 0xa43720
    std::string profile=Argument(L,1),file=Argument(L,2);
    auto location=Locate(L,FileType(L,3),true);
    // This binding adds a second separator before the profile. The file
    // info and delete bindings below concatenate the directory directly.
    auto path=location.directory+"\\"+profile+"\\"+file+"."+location.extension;
    lua_pushstring(L,path.c_str());
    return 1;
}

int GetSpecialFolder(lua_State* L) {                                           // 0xa43cf0
    auto& paths=Host(L).paths;
    std::string directory;
    switch (int(FileType(L,1))) {
    case SFT_SaveGame:
    case SFT_CampaignSave: directory=paths.SaveGames(L);break;
    case SFT_Replay: directory=paths.Replays(L);break;
    case 2: directory=paths.directories.Screenshots(L);break;
    }
    lua_pushstring(L,directory.c_str());
    return 1;
}

std::string ProfilePath(lua_State* L) {
    auto location=Locate(L,FileType(L,3),false);
    std::string path=location.directory+Argument(L,1)+"\\";
    return path+Argument(L,2)+"."+location.extension;
}

int RemoveSpecialFile(lua_State* L) {                                          // 0xa43ee0
    auto path=ProfilePath(L);
    if (auto remove=Host(L).remove) DISK_RequestDelete(path.c_str(),remove);
    return 0;
}

int GetSpecialFileInfo(lua_State* L) {                                         // 0xa443c0
    auto path=ProfilePath(L);
    auto& host=Host(L);
    auto stat=host.stat?host.stat:disk::StatLocal;
    DiskFileInfo info{};
    if (stat(path.c_str(),info)) return disk::PushFileInfo(L,info,host.localTime);
    lua_pushnil(L);
    return 1;
}

int RemoveProfileDirectories(lua_State* L) {                                   // 0xa44bc0
    auto& host=Host(L);
    std::string names[4];
    for (int i=0;i<4;++i) {
        auto root=i%2?host.paths.SaveGames(L):host.paths.Replays(L);
        names[i]=root+Argument(L,1);
    }
    if (host.remove) for (auto& name:names) DISK_RequestDelete(name.c_str(),host.remove);
    return 0;
}

int CopyCurrentReplay(lua_State* L) {                                          // 0xa44f00
    auto& host=Host(L);
    auto root=host.paths.Replays(L);
    auto prefix=root+Argument(L,1)+"\\";
    auto extension=host.paths.ReplayExtension();
    auto from=prefix+LOC(L,"<LOC Engine0030>LastGame")+"."+extension;
    auto to=prefix+Argument(L,2)+"."+extension;
    std::string error;
    if (host.copy && !host.copy(gpg::STR_Utf8ToWide(from.c_str()).c_str(),
                               gpg::STR_Utf8ToWide(to.c_str()).c_str(),false,error))
        gpg::LOG_Printf("Unable to copy replay file: %s",error.c_str());
    return 0;
}

const LuaBinding bindings[]={
    {"GetSpecialFiles","table GetSpecialFiles(string type)- returns a table of strings which are the names of files in special locations (currently SaveFile, Replay)",GetSpecialFiles},
    {"GetSpecialFilePath","string GetSpecialFilePath(string profilename, string filename, string type) - Given the base name of a special file, retuns the complete path",GetSpecialFilePath},
    {"GetSpecialFolder","string GetSpecialFolder(string type)",GetSpecialFolder},
    {"RemoveSpecialFile","RemoveSpecialFile(string profilename, string basename, string type) - remove a profile based file from the disc",RemoveSpecialFile},
    {"GetSpecialFileInfo","table GetSpecialFileInfo(string profileName, string basename, string type) - get information on a profile based file, nil if unable to find",GetSpecialFileInfo},
    {"RemoveProfileDirectories","RemoveProfileDirectories(string profile) - Removes the profile directory and all special files",RemoveProfileDirectories},
    {"CopyCurrentReplay","CopyCurrentReplay(string profile, string newFilename) - copy the current replay to another file",CopyCurrentReplay}
};
} // namespace

SpecialFileBindings::SpecialFileBindings(LuaInitGroups& groups,SpecialFileServices& host)
    : mList(groups.user,bindings[0],"<global>",nullptr,&host),
      mPath(groups.user,bindings[1],"<global>",nullptr,&host),
      mFolder(groups.user,bindings[2],"<global>",nullptr,&host),
      mRemove(groups.user,bindings[3],"<global>",nullptr,&host),
      mInfo(groups.user,bindings[4],"<global>",nullptr,&host),
      mRemoveProfile(groups.user,bindings[5],"<global>",nullptr,&host),
      mCopy(groups.user,bindings[6],"<global>",nullptr,&host) {}

void RegisterSpecialFileLua(lua_State* L,SpecialFileServices& host) {
    RegisterLuaBindings(L,bindings,7,&host);
}
} // namespace Moho
