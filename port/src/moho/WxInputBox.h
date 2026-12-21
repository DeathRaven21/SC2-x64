#pragma once
#include "Console.h"
#include "ScrGotoDialog.h"

namespace Moho {
class WWxInputBox;

struct WxInputBoxHost {
    using Handle=std::uintptr_t;
    using Kind=ScrGotoHost::Kind;
    virtual ~WxInputBoxHost()=default;
    // Child controls and sizers belong to the dialog. Copy all borrowed text
    // before returning and disconnect the dialog object on DestroyDialog.
    virtual void CreateDialog(WWxInputBox&,const ScrWindowSpec&)=0;
    virtual Handle BoxSizer(int orientation)=0;
    virtual void SetMinSize(Handle sizer,int width,int height)=0;
    virtual Handle CreateControl(Kind,const ScrWindowSpec&)=0;
    virtual void AddControl(Handle sizer,Handle control,int proportion,int flags,int border)=0;
    virtual void AddSizer(Handle parent,Handle child,int proportion,int flags,int border)=0;
    virtual void SetDefault(Handle button)=0;
    virtual void SetSizer(Handle sizer,bool deleteOld)=0;
    virtual void Fit(Handle sizer)=0;
    virtual std::wstring Value(Handle input)=0;
    virtual int ShowModal()=0;
    virtual void DestroyDialog()=0;
};

class WWxInputBox {
public:
    static constexpr int Accept=5100,Cancel=5101;
    WWxInputBox(WxInputBoxHost&,const char* title,const char* initial,const char* prompt,
                std::string& result);                                          // 0x52d6e0
    ~WWxInputBox();
    WWxInputBox(const WWxInputBox&)=delete;
    WWxInputBox& operator=(const WWxInputBox&)=delete;
    // Called by the platform while accepting the dialog, before ShowModal returns.
    bool TransferDataFromWindow();                                             // 0x52de20
    static bool Show(WxInputBoxHost&,const char* title,const char* initial,
                     const char* prompt,std::string& result);                   // 0x52dee0
private:
    WxInputBoxHost& mHost;
    std::string& mResult;
    WxInputBoxHost::Handle mInput=0;
};

class WxInputBoxCommand {
public:
    WxInputBoxCommand(Console&,WxInputBoxHost&);
private:
    CConFunc mCommand;
};

} // namespace Moho
