#pragma once
#include "UserPrefs.h"
#include <memory>
#include <string>
#include <utility>

namespace Moho {
// The caller chooses the local data root and executable directory. All
// filesystem operations are explicit so tests can supply a private tree.
struct UserPrefsFiles {
    virtual ~UserPrefsFiles()=default;
    virtual bool LocalDirectory(std::wstring&) const=0;
    virtual std::string LaunchDirectory() const=0;
    virtual void Create(const std::wstring&)=0;
    virtual bool Exists(const std::wstring&) const=0;
    virtual bool Publish(const std::wstring& from,const std::wstring& to,bool replace)=0;
    virtual bool Write(const std::wstring& path,const CUserPrefs&)=0;
    virtual bool Execute(lua_State*,const std::string& file,const LuaReference& env) const;
};

// An explicit root keeps a preview or embedding application independent of
// the process user's profiles. The caller supplies the executable directory
// that contains the path to ../Installed.Prefs.
class WindowsUserPrefsFiles final : public UserPrefsFiles {
public:
    WindowsUserPrefsFiles(std::wstring localRoot,std::string exeDirectory)
        : local(std::move(localRoot)),launch(std::move(exeDirectory)) {}
    bool LocalDirectory(std::wstring&) const override;
    std::string LaunchDirectory() const override { return launch; }
    void Create(const std::wstring&) override;
    bool Exists(const std::wstring&) const override;
    bool Publish(const std::wstring& from,const std::wstring& to,bool replace) override;
    bool Write(const std::wstring&,const CUserPrefs&) override;
private:
    std::wstring local;
    std::string launch;
};

// Load before binding the UI. A reload replaces the VM and all of its
// references. The host must outlive this owner.
class UserPrefsStore {
public:
    explicit UserPrefsStore(UserPrefsFiles& host) : files(host) {}
    UserPrefsStore(const UserPrefsStore&)=delete;
    UserPrefsStore& operator=(const UserPrefsStore&)=delete;
    CUserPrefs& Get();                                                        // 0xaca9b0
    CUserPrefs* Current() const { return current.get(); }
    bool Load(const std::string& name="Game.prefs",const char* displayName=nullptr); // 0xaca0f0
    bool Save();                                                              // 0xacaa30
private:
    UserPrefsFiles& files;
    std::unique_ptr<CUserPrefs> current;
    bool Run(CUserPrefs&,const std::string& path) const;
    bool Move(const std::wstring& from,const std::wstring& to);                  // 0xac9bc0
    bool SaveFile(const CUserPrefs&);                                          // 0xacaa50
};
} // namespace Moho
