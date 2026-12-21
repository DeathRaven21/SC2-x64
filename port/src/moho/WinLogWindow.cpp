#include "WinLogWindow.h"
#include "CommandLine.h"
#include "gpg/Str.h"
#include <algorithm>
#include <cstring>
#include <sstream>

namespace Moho {
namespace {
constexpr const char* options[]{"Options.Log.Debug","Options.Log.Info","Options.Log.Warn",
                                "Options.Log.Error","Options.Log.Custom"};
constexpr const wchar_t* labels[]{L"Debug",L"Info",L"Warn",L"Error",L"Custom"};
constexpr int firstCheck=900,filterId=905,clearId=906;
using Control=WinLogWindowHost::Control;
using Sizer=WinLogWindowHost::Sizer;

void Indent(std::wostream& stream,std::size_t spaces) {
    for (std::size_t i=0;i<spaces;++i) stream.put(L' ');
}
}

WWinLogWindow::WWinLogWindow(ManagedWindows& windows,WinLogWindowHost& host,
                             CWinLogTarget& target,const CommandLine& command)
    : WWinManagedDialog(windows,host,L"Moho Log",L"MohoDialogBox"),mHost(host),
      mTarget(target),mCommand(command) {
    host.CreateSizer(Sizer::Main,8);
    host.CreateControl(Control::Group,{-1,L"Show",{},{},0,L"groupBox"});
    host.CreateSizer(Sizer::Options,4);
    for (int i=0;i<5;++i)
        host.CreateControl(Control::Check,{firstCheck+i,labels[i],{},{},0,L"check"});
    host.CreateControl(Control::Filter,{filterId,L"",{},{},0,L"text"});
    for (int i=0;i<5;++i)
        host.SetChecked(firstCheck+i,host.ReadBool(options[i],i!=0));
    mFilter=host.ReadString("Options.Log.Filter","*DEBUG:");
    host.SetFilter(gpg::STR_Utf8ToWide(mFilter.c_str()));
    for (int i=0;i<5;++i) host.AddControl(Sizer::Options,firstCheck+i,0,0,0);
    host.AddControl(Sizer::Options,filterId,1,0x800,0);
    host.CreateControl(Control::Output,{-1,L"",{},{384,512},0x40008030,L"text"});
    host.AddOptions(0,0x2000,0);
    host.CreateControl(Control::Clear,{clearId,L"Clear",{},{},0,L"button"});
    host.AddControl(Sizer::Main,clearId,0,0x400,0);
    host.AddControl(Sizer::Main,-1,1,0x2000,0);
    host.SetSizer(*this,true,true);
    host.SetSizeHints();
    host.Fit();

    const int h=host.ReadInt("Windows.Log.height",-1);
    const int w=host.ReadInt("Windows.Log.width",-1);
    const int y=host.ReadInt("Windows.Log.y",-1);
    const int x=host.ReadInt("Windows.Log.x",-1);
    host.SetRect({x,y,w,h},3);
    Refresh();
    mInitializing=false;
}

WWinLogWindow::~WWinLogWindow() { mTarget.Detach(*this); }

void WWinLogWindow::OnControl(int id) {
    if (id>=firstCheck && id<=filterId) OnFilter();
    else if (id==clearId) OnClear();
}

void WWinLogWindow::OnClear() {
    mHost.ClearOutput();
    mDisplayed=0;
    mTarget.ClearHistory(mScopes);
}

void WWinLogWindow::OnFilter() {
    if (mInitializing) return;
    Refresh();
    for (int i=0;i<5;++i) mHost.WriteBool(options[i],mHost.Checked(firstCheck+i));
    mHost.WriteString("Options.Log.Filter",mFilter);
}

void WWinLogWindow::Scroll() {
    const auto position=unsigned(mHost.LastPosition());
    mHost.Scroll(0x115,(position<<16)|5);
}

void WWinLogWindow::Refresh() {
    mMask=0;
    for (int i=0;i<5;++i)
        if (mHost.Checked(firstCheck+i)) mMask|=1u<<i;
    auto filter=gpg::STR_WideToUtf8(mHost.Filter().c_str());
    mFilter=gpg::STR_ToLower(filter.c_str());
    bool shown=mHost.OutputShown();
    if (shown) mHost.ShowOutput(false);
    mHost.ClearOutput();
    mDisplayed=0;
    mScopes.clear();
    for (auto& record:mTarget.History()) Render(record);
    if (shown) mHost.ShowOutput(true);
    Scroll();
}

void WWinLogWindow::Render(const WinLogRecord& record) {
    if (mScopes.size()>record.depth) mScopes.resize(record.depth);
    mDisplayed=std::min(mDisplayed,mScopes.size());
    if (record.kind==WinLogRecord::Scope) {
        mScopes.push_back(record.text);
        return;
    }
    if (record.kind!=WinLogRecord::Message) return;
    if (!(mMask&(1u<<(unsigned(record.category)&31)))) {
        if (!(mMask&16)) return;
        auto lower=gpg::STR_ToLower(record.text.c_str());
        if (!std::strstr(lower.c_str(),mFilter.c_str())) return;
    }

    if (mDisplayed<mScopes.size()) {
        mHost.TextColor(0,0,0);
        std::wostringstream scopes;
        for (;mDisplayed<mScopes.size();++mDisplayed) {
            Indent(scopes,4*mDisplayed);
            scopes<<gpg::STR_Utf8ToWide(mScopes[mDisplayed].c_str())<<L'\n';
        }
        mHost.Append(scopes.str());
    }
    std::wostringstream out;
    auto spaces=4*mScopes.size();
    Indent(out,spaces);
    switch (record.category) {
    case 0: mHost.TextColor(72,72,160);out<<L"DEBUG: ";spaces+=7;break;
    case 2: mHost.TextColor(247,161,0);out<<"WARNING: ";spaces+=9;break;
    case 3: mHost.TextColor(255,0,0);out<<"ERROR: ";spaces+=7;break;
    default: mHost.TextColor(0,0,0);out<<L"INFO: ";spaces+=6;break;
    }
    bool newline=false;
    const char* p=record.text.c_str();
    for (;;) {
        wchar_t c;
        p=gpg::STR_DecodeUtf8Char(p,&c);
        if (!c) break;
        if (newline) Indent(out,spaces);
        out.put(c);
        newline=c==L'\n';
    }
    if (!newline) out.put(L'\n');
    mHost.Append(out.str());
    if (record.category>=2 && mCommand.Find("/edit")) Show(true);
}

void WWinLogWindow::OnLogAddition() {
    const auto& messages=mTarget.History();
    auto first=messages.size();
    mTarget.Drain();
    // The original starts from the old count even when the drain evicted
    // an equally sized batch from the front.
    while (first<messages.size()) Render(messages[first++]);
    Scroll();
}

void WWinLogWindow::OnMove() {
    if (mInitializing) return;
    mHost.WriteInt("Windows.Log.x",mHost.Position().x);
    mHost.WriteInt("Windows.Log.y",mHost.Position().y);
}

void WWinLogWindow::OnSize() {
    mHost.SizeEvent();
    if (mInitializing) return;
    mHost.WriteInt("Windows.Log.width",mHost.Size().width);
    mHost.WriteInt("Windows.Log.height",mHost.Size().height);
}

} // namespace Moho
