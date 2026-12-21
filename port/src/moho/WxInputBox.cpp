#include "WxInputBox.h"
#include "gpg/Str.h"

namespace Moho {

WWxInputBox::WWxInputBox(WxInputBoxHost& host,const char* title,const char* initial,
                         const char* prompt,std::string& result)
    : mHost(host),mResult(result) {
    using Kind=WxInputBoxHost::Kind;
    host.CreateDialog(*this,{-1,gpg::STR_Utf8ToWide(title).c_str(),{},{},0x20000800,L"dialog"});
    const auto root=host.BoxSizer(8);
    host.SetMinSize(root,500,0);
    const auto label=host.CreateControl(Kind::Label,
        {-1,gpg::STR_Utf8ToWide(prompt).c_str(),{},{},0,L"message"});
    host.AddControl(root,label,0,0x9f0,10);
    mInput=host.CreateControl(Kind::Text,
        {-1,gpg::STR_Utf8ToWide(initial).c_str(),{},{},0,L"text"});
    host.AddControl(root,mInput,1,0x20f0,10);
    const auto buttons=host.BoxSizer(4);
    const auto ok=host.CreateControl(Kind::Button,{Accept,L"OK",{},{},0,L"button"});
    host.AddControl(buttons,ok,0,0xf0,10);
    const auto cancel=host.CreateControl(Kind::Button,{Cancel,L"Cancel",{},{},0,L"button"});
    host.AddControl(buttons,cancel,0,0xf0,10);
    host.AddSizer(root,buttons,0,0x900,0);
    host.SetDefault(ok);
    host.SetSizer(root,true);
    host.Fit(root);
}

WWxInputBox::~WWxInputBox() { mHost.DestroyDialog(); }                         // 0x52ddf0

bool WWxInputBox::TransferDataFromWindow() {
    mResult=gpg::STR_WideToUtf8(mHost.Value(mInput).c_str());
    return true;
}

bool WWxInputBox::Show(WxInputBoxHost& host,const char* title,const char* initial,
                       const char* prompt,std::string& result) {
    WWxInputBox dialog(host,title,initial,prompt,result);
    return host.ShowModal()==Accept;
}

// 0x1067590, 0x52df70, 0x109ca60. The help text preserves the original spelling.
WxInputBoxCommand::WxInputBoxCommand(Console& console,WxInputBoxHost& host)
    : mCommand(console,"WxInputBox","Text the WWxInputBox dialog.",[&host](const ConsoleArgs&) {
        std::string answer;
        if (WWxInputBox::Show(host,"What?","default","Type your answer below.",answer))
            ConsolePrint("You entered \"%s\"",answer.c_str());
        else ConsolePrint("Canceled");
    }) {}

} // namespace Moho
