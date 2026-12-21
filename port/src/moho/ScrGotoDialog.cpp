#include "ScrGotoDialog.h"
#include "gpg/Str.h"
#include <cstdlib>

namespace Moho {
namespace {
constexpr char X[]="Windows.Debug.Goto.x";
constexpr char Y[]="Windows.Debug.Goto.y";
}

ScrGotoDialog::ScrGotoDialog(ScrGotoHost& host,ScrWindowPreferences& options)
    : mHost(host),mOptions(options) {
    const int y=options.ReadInt(Y,-1);
    const int x=options.ReadInt(X,-1);
    host.CreateDialog(*this,{-1,L"Goto",{x,y},{},0x20000800,L"ScrGotoDialog"});
    const auto root=host.BoxSizer(8);
    const auto first=host.BoxSizer(4);
    const auto second=host.BoxSizer(4);
    host.AddSizer(root,first,0,0,0);
    host.AddSizer(root,second,0,0,0);
    using Kind=ScrGotoHost::Kind;
    const auto label=host.CreateControl(Kind::Label,{-1,L"Goto",{},{},0,L"message"});
    host.AddControl(first,label,0,0x50,10);
    mInput=host.CreateControl(Kind::Text,{-1,L"",{},{96,-1},0,L"text"});
    host.AddControl(first,mInput,0,0x70,10);
    const auto ok=host.CreateControl(Kind::Button,{Accept,L"Goto",{},{48,-1},0,L"button"});
    host.SetDefault(ok);
    host.AddControl(second,ok,0,0xd0,10);
    const auto cancel=host.CreateControl(Kind::Button,{Cancel,L"Cancel",{},{48,-1},0,L"button"});
    host.AddControl(second,cancel,0,0xd0,10);
    host.Fit(root);
    host.SetSizer(root,true);
    mCreating=false;
}

ScrGotoDialog::~ScrGotoDialog() { mHost.DestroyDialog(); }

void ScrGotoDialog::OnMove() {
    if (mCreating) return;
    mOptions.WriteInt(X,mHost.Position().x);
    mOptions.WriteInt(Y,mHost.Position().y);
}

void ScrGotoDialog::OnAccept() { mHost.EndModal(Accept); }

int ScrGotoDialog::Line() const {
    const auto value=gpg::STR_WideToUtf8(mHost.Value(mInput).c_str());
    return std::atoi(value.c_str());
}

std::optional<int> ScrGotoDialog::ShowModal() {
    if (mHost.ShowModal()!=Accept) return std::nullopt;
    return Line();
}

} // namespace Moho
