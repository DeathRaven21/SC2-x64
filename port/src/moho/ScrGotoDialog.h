#pragma once
#include "WindowHost.h"
#include <optional>
#include <string>

namespace Moho {

struct ScrWindowPreferences {
    virtual ~ScrWindowPreferences()=default;
    virtual int ReadInt(const std::string& key,int fallback)=0;
    virtual void WriteInt(const std::string& key,int value)=0;
};

struct ScrWindowSpec {
    int id;
    const wchar_t* title;
    WindowPoint position;
    WindowSize size;
    std::uint32_t style;
    const wchar_t* name;
};

class ScrGotoDialog;
struct ScrGotoHost {
    using Handle=std::uintptr_t;
    enum class Kind { Label, Text, Button };
    virtual ~ScrGotoHost()=default;
    // All children and sizers belong to this dialog until DestroyDialog.
    virtual void CreateDialog(ScrGotoDialog&,const ScrWindowSpec&)=0;
    virtual Handle BoxSizer(int orientation)=0;
    virtual void AddSizer(Handle parent,Handle child,int proportion,int flags,int border)=0;
    virtual Handle CreateControl(Kind,const ScrWindowSpec&)=0;
    virtual void SetDefault(Handle button)=0;
    virtual void AddControl(Handle sizer,Handle control,int proportion,int flags,int border)=0;
    virtual void Fit(Handle sizer)=0;
    virtual void SetSizer(Handle sizer,bool deleteOld)=0;
    virtual WindowPoint Position()=0;
    virtual std::wstring Value(Handle control)=0;
    virtual int ShowModal()=0;
    virtual void EndModal(int code)=0;
    virtual void DestroyDialog()=0;
};

class ScrGotoDialog {
public:
    static constexpr int Accept=5100,Cancel=5101;
    ScrGotoDialog(ScrGotoHost&,ScrWindowPreferences&);                            // 0x4efd30
    ~ScrGotoDialog();                                                            // 0x4f0490
    ScrGotoDialog(const ScrGotoDialog&)=delete;
    ScrGotoDialog& operator=(const ScrGotoDialog&)=delete;
    void OnMove();                                                               // 0x4f04a0
    void OnAccept();                                                             // 0x4f05c0
    int Line() const;                                                            // 0x4f05e0
    std::optional<int> ShowModal();
private:
    ScrGotoHost& mHost;
    ScrWindowPreferences& mOptions;
    ScrGotoHost::Handle mInput=0;
    bool mCreating=true;
};

} // namespace Moho
