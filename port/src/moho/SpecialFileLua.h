#pragma once
#include "DiskBootstrap.h"
#include "DiskLua.h"
#include "LuaBinder.h"
#include "SpecialDirectories.h"
#include "SpecialFileIndex.h"

namespace Moho {
struct SpecialFileSearch {
    using Handle=std::uintptr_t;
    static constexpr Handle invalid=~Handle{};
    struct Entry {
        bool directory=false;
        std::wstring name;
    };
    static SpecialFileSearch& Get();
    virtual ~SpecialFileSearch()=default;
    virtual Handle First(const wchar_t* pattern,Entry&)=0;
    virtual bool Next(Handle,Entry&)=0;
    virtual unsigned LastError()=0;
    virtual void Close(Handle)=0;
};

// Bindings borrow this host. Profile deletion and replay copying require
// explicit services from the session owner.
struct SpecialFileServices {
    SpecialDirectories& paths;
    SpecialFileSearch& search;
    bool (*stat)(const char*,DiskFileInfo&)=nullptr;
    disk::WriteTime localTime=disk::LocalWriteTime;
    DiskShellOperation remove=nullptr;
    bool (*copy)(const wchar_t* from,const wchar_t* to,bool failIfExists,std::string& error)=nullptr;
};

void FindSpecialFiles(SpecialFileServices&,const std::string& directory,const std::string& extension,
                      SpecialFileIndex&);

struct SpecialFileBindings {
    SpecialFileBindings(LuaInitGroups&,SpecialFileServices&);
private:
    CScrLuaBinder mList,mPath,mFolder,mRemove,mInfo,mRemoveProfile,mCopy;
};
void RegisterSpecialFileLua(lua_State*,SpecialFileServices&);
} // namespace Moho
