#pragma once
#include "LuaObject.h"
#include "ScriptState.h"
#include "ScrBreakpoints.h"
#include <functional>
#include <iosfwd>

namespace Moho {
// The preferences table lives in a dedicated data VM. Values returned by
// Read, Root and Option are references into that VM and must not outlive it.
class CUserPrefs final : public ScrBreakpointPreferences {
public:
    using Strings=std::vector<std::string>;
    CUserPrefs();                                                              // 0xac7f90
    ~CUserPrefs() override=default;                                             // 0xac8020
    CUserPrefs(const CUserPrefs&)=delete;
    CUserPrefs& operator=(const CUserPrefs&)=delete;
    const std::string& BaseName() const { return baseName; }                   // 0xac80f0
    const std::string& FileName() const { return file; }                       // 0xac8100
    bool HasFile() const override { return !file.empty(); }
    void SetLocation(std::string name,std::string path) {
        baseName=std::move(name);
        file=std::move(path);
    }
    // The owner supplies persistence. No ambient player profile is opened.
    std::function<void(const CUserPrefs&)> save;
    void Save() override { if (save) save(*this); }

    // SavePreferences marks this for the owning loop to service.
    void RequestSave() { pending=true; }                                       // 0xacb520
    bool SavePending() const { return pending; }
    // The overwrite warning consults a separate flag. A PC load failure
    // leaves it clear even when the old file is renamed to .bad.
    bool Corrupted() const { return corrupted; }                               // 0xaca0e0
    void Flush() {
        if (!pending) return;
        pending=false;
        if (HasFile()) Save();
    }

    lua_State* State() const { return vm.Get(); }                              // 0xac9ad0
    LuaObject Root() const { return root; }                                    // 0xac8e50
    LuaObject Read(const std::string& key) const;                              // 0xac8e90
    LuaObject Option(const std::string& key) const;                            // 0xac8c70
    bool ReadBool(const std::string&,bool fallback) const;                     // 0xac8110
    int ReadInt(const std::string&,int fallback) const;                        // 0xac81f0
    float ReadFloat(const std::string&,float fallback) const;                  // 0xac82d0
    unsigned ReadHex(const std::string&,unsigned fallback) const;              // 0xac83b0
    std::string ReadString(const std::string&,const std::string& fallback) const; // 0xac8570
    Strings ReadList(const std::string&,const Strings& fallback) override;     // 0xac8690

    void WriteBool(const std::string&,bool);                                   // 0xac8b40
    void WriteInt(const std::string&,int);                                     // 0xac8b60
    void WriteFloat(const std::string&,float);                                 // 0xac8b80
    void WriteHex(const std::string&,unsigned);                                // 0xac8ba0
    void WriteString(const std::string&,const std::string&);                   // 0xac8c10
    void WriteList(const std::string&,const Strings&) override;                // 0xac8c30
    void WriteObject(const std::string&,const LuaObject&);                     // 0xac8c50

    // Called from the user layer for an explicit profile request. The ID
    // is display metadata supplied by the host, or zero when unavailable.
    void SelectProfile(lua_State* user,const std::string& name,
                       unsigned accountId=0);                                 // 0xac9c00
    void RefreshProfileName(const std::string& name);                            // 0xaca790

    void WriteText(std::ostream&) const;                                       // 0xac8f10
    void Log() const;                                                          // 0xac94c0
private:
    bool pending=false,corrupted=false;
    friend class UserPrefsStore;
    std::string baseName,file;
    ScriptState vm;
    LuaObject root;
    void Assign(const std::string&,const LuaObject&);
};
} // namespace Moho
