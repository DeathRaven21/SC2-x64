#include "../src/moho/WinLogWindow.h"
#include "../src/moho/CommandLine.h"
#include "winlog_window_fixture.h"

namespace logui {
using namespace Moho;
static Console commands;
static std::unique_ptr<ManagedWindows> windows;
static std::unique_ptr<CWinLogTarget> target;
static std::unique_ptr<WWinLogWindow> window;
static WWinLogWindow* current;
static std::unique_ptr<CommandLine> command;
struct Host final : WinLogWindowHost,WinLogTargetHost {
    int NewEventType() override { return 10000; }
    WinLogDialog& CreateLogWindow(CWinLogTarget& t) override {
        window=std::make_unique<WWinLogWindow>(*windows,*this,t,*command);
        return *window;
    }
    void Post(WinLogDialog& w,const CLogAdditionEvent& e) override {
        Check(&w==window.get() && e.type==10000);
        std::putchar('p');
    }
    void CreateManaged(WWinManagedWindow&,bool frame,int id,const wchar_t* title,
                       WindowPoint point,WindowSize size,unsigned style,const wchar_t* name) override {
        Check(!frame);
        Widget('D',id,title,point.x,point.y,size.width,size.height,style,name);
    }
    void QueueDestroy(WWinManagedWindow&) override { std::abort(); }
    void DestroyManaged(WWinManagedWindow&) override { std::putchar('X'); }
    void CreateSizer(Sizer s,int orientation) override { logui::Sizer(s==Sizer::Options,orientation); }
    void CreateControl(Control kind,const ScrWindowSpec& c) override {
        Widget("GcFOB"[unsigned(kind)],c.id,c.title,c.position.x,c.position.y,
               c.size.width,c.size.height,c.style,c.name);
    }
    void AddControl(Sizer s,int id,int p,int flags,int border) override {
        Add(s==Sizer::Options,id,p,flags,border);
    }
    void AddOptions(int p,int flags,int border) override { Add(false,-2,p,flags,border); }
    void SetSizer(WWinLogWindow& w,bool enabled,bool old) override {
        current=&w;
        logui::SetSizer(enabled,old);
    }
    void SetSizeHints() override { std::putchar('h'); }
    void Fit() override { std::putchar('z'); }
    void SetRect(WindowRect r,int f) override { logui::SetRect(r.x,r.y,r.width,r.height,f); }
    bool ReadBool(const std::string& k,bool v) override { return logui::ReadBool(k,v); }
    int ReadInt(const std::string& k,int v) override { return logui::ReadInt(k,v); }
    std::string ReadString(const std::string& k,const std::string& v) override { return logui::ReadString(k,v); }
    void WriteInt(const std::string& k,int v) override { logui::WriteInt(k,v); }
    void WriteBool(const std::string& k,bool v) override { logui::WriteBool(k,v); }
    void WriteString(const std::string& k,const std::string& v) override { logui::WriteString(k,v); }
    bool Checked(int id) const override { return logui::Checked(id); }
    void SetChecked(int id,bool v) override { logui::SetChecked(id,v); }
    void SetFilter(const std::wstring& s) override { logui::SetFilter(s.c_str()); }
    std::wstring Filter() const override { return GetFilter(); }
    bool DialogShown() const override { return dialog; }
    void ShowDialog(bool v) override { logui::Show(true,v); }
    bool OutputShown() const override { return output; }
    void ShowOutput(bool v) override { logui::Show(false,v); }
    void ClearOutput() override { std::putchar('E'); }
    void TextColor(unsigned r,unsigned g,unsigned b) override { logui::TextColor(r,g,b); }
    void Append(const std::wstring& text) override { logui::Append(text.c_str()); }
    int LastPosition() const override { return Last(); }
    void Scroll(unsigned m,unsigned a) override { logui::Scroll(m,a); }
    WindowPoint Position() const override { WindowPoint p;logui::Position(p.x,p.y);return p; }
    WindowSize Size() const override { WindowSize s;logui::Size(s.width,s.height);return s; }
    void SizeEvent() override { std::putchar('e'); }
};
static Host host;
static void Event(unsigned i) {
    if (i==0) current->OnLogAddition();
    else if (i<=7) current->OnControl(899+int(i));
    else if (i==8) current->OnSize();
    else current->OnMove();
}
static void Setup() {}
static void Begin() {
    command=std::make_unique<CommandLine>(1+int(trial%2),args);
    windows=std::make_unique<ManagedWindows>();
    target=std::make_unique<CWinLogTarget>(host,commands);
}
static void Open() {
    target->Drain();
    target->EnsureWindow();
}
static void Message(int cat,const char* text,const List& scopes,unsigned previous) {
    target->OnMessage(cat,text,scopes,int(previous));
}
static void End() {
    window.reset();
    current=nullptr;
    target.reset();
    windows.reset();
    command.reset();
}
} // namespace logui
int main(int argc,char** argv) { return logui::Run(argc>1?unsigned(std::atoi(argv[1])):256); }
