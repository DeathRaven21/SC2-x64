#include "UserPrefsStore.h"
#include "DiagnosticFiles.h"
#include "DiskBootstrap.h"
#include "DiskPath.h"
#include "LocalGameDirectories.h"
#include "gpg/Str.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
bool UserPrefsFiles::Execute(lua_State* L,const std::string& file,const LuaReference& env) const {
    return DISK_RunScript(L,file.c_str(),&env);
}
CUserPrefs& UserPrefsStore::Get() {
    if (!current) {
        current=std::make_unique<CUserPrefs>();
        current->save=[this](const CUserPrefs& data){ if (data.HasFile()) SaveFile(data); };
    }
    return *current;
}

bool UserPrefsStore::Run(CUserPrefs& prefs,const std::string& path) const {
    auto* L=prefs.State();
    // A failed script can have assigned values before the error. Publish
    // the private environment only after the whole chunk returns normally.
    lua_newtable(L);
    LuaObject root(L,-1);
    LuaReference env(L,-1);
    lua_pop(L,1);
    if (!files.Execute(L,path,env)) return false;
    prefs.root=root;
    return true;
}
bool UserPrefsStore::Move(const std::wstring& from,const std::wstring& to) {
    return files.Publish(from,to,files.Exists(to));
}

bool UserPrefsStore::Load(const std::string& name,const char* displayName) {
    auto data=std::make_unique<CUserPrefs>();
    bool valid=true,loaded=false;
    std::wstring folder;
    if (files.LocalDirectory(folder)) {
        auto& names=GamePathNames::Get();
        folder+=L"\\"+gpg::STR_Utf8ToWide(names.publisher.c_str());
        files.Create(folder);
        folder+=L"\\"+gpg::STR_Utf8ToWide(names.game.c_str());
        files.Create(folder);
        auto path=folder+L"\\"+gpg::STR_Utf8ToWide(name.c_str());
        data->SetLocation(name,gpg::STR_WideToUtf8(path.c_str()));
        auto& diagnostics=DiagnosticFiles::Get();
        diagnostics.SetDirectory(folder.c_str());
        diagnostics.Add(path.c_str());
        if (files.Exists(path)) {
            loaded=Run(*data,data->FileName()) && data->ReadInt("version.major",0)==1;
            if (!loaded) {
                valid=false;
                Move(path,path+L".bad");
            }
        }
    }
    if (!loaded) {
        disk::Path installed(files.LaunchDirectory().c_str());
        installed.Append("../Installed.Prefs");                                // 0xacf110
        if (!Run(*data,installed.Windows())) {
            lua_newtable(data->State());
            data->root=LuaObject(data->State(),-1);
            lua_pop(data->State(),1);
        }
    }
    data->WriteInt("version.major",1);
    if (displayName) data->RefreshProfileName(displayName);
    data->save=[this](const CUserPrefs& value){ if (value.HasFile()) SaveFile(value); };
    current=std::move(data);
    return valid;
}

bool UserPrefsStore::SaveFile(const CUserPrefs& data) {
    auto path=gpg::STR_Utf8ToWide(data.FileName().c_str());
    auto temp=path+L".new";
    if (!files.Write(temp,data)) return false;
    return Move(temp,path);
}
bool UserPrefsStore::Save() {
    return current && current->HasFile() && SaveFile(*current);
}
} // namespace Moho
