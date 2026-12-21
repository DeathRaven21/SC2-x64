#include "../src/moho/WinLogTarget.h"
#include "winlog_fixture.h"
#include <cstring>
#include <algorithm>

namespace winlog {
using namespace Moho;
struct Window : WinLogDialog {
    bool Shown() const override { return visible; }
    void Show(bool on) override { Display(on); }
};
static Window window;
static Console console;
static std::unique_ptr<CWinLogTarget> target;
struct Host : WinLogTargetHost {
    int NewEventType() override { return 10000; }
    WinLogDialog& CreateLogWindow(CWinLogTarget& value) override {
        Check(&value==target.get());
        NewWindow();
        return window;
    }
    void Post(WinLogDialog& w,const CLogAdditionEvent& event) override {
        auto copy=event.Clone();
        Check(&w==&window && copy.get()!=&event);
        Posted(copy->type,copy->id);
    }
};
static Host host;
static void Records() {
    WinLogRecord value{WinLogRecord::Scope,2,3,"window nested diagnostics"};
    auto copy=value;
    std::vector<WinLogRecord> records;
    for (int i=0;i<4;++i) {
        value.category=i;
        records.push_back(value);
    }
    std::reverse(records.begin(),records.end());
    std::copy_backward(records.begin(),records.end()-1,records.end());
    std::fill_n(records.begin(),1,copy);
    for (auto& r:records) Row(int(r.kind),r.depth,r.category,r.text);
}
static void Begin() {
    target=std::make_unique<CWinLogTarget>(host,console);
    Check(target->mNode && target->EventType()==10000);
    for (const char* name:{"WIN_ShowLogDialog","WIN_ToggleLogDialog"})
        std::printf("%s %s\n",name,console.Find(name)->Help());
}
static void Create() { Check(&target->EnsureWindow()==&window); }
static void Destroy() { target->Detach(window);DropWindow(); }
static void Execute(const char* text) { console.Execute(text); }
static void Toggle() { target->Toggle(); }
static void Show(bool on) { target->Show(on); }
static void Message(int category,const std::string& text,const List& scopes,int previous) {
    target->OnMessage(category,text,scopes,previous);
}
static void Context() {
    gpg::LogContext scope("app");
    gpg::LOG_Write(1,"boot");
    gpg::LogContext nested("simulation");
    gpg::LOG_Write(2,"unit");
    gpg::LOG_Write(1,"ok");
}
static unsigned Drain() {
    target->Drain();
    for (auto& r:target->History()) Row(int(r.kind),r.depth,r.category,r.text);
    return unsigned(target->History().size());
}
static std::wstring Format(unsigned i) { return WIN_Format("line %u/%s",i,"\xc3\xa9"); }
static void Finish() {
    target.reset();
    Check(!console.Find("WIN_ShowLogDialog") && !console.Find("WIN_ToggleLogDialog"));
}
} // namespace winlog
int main(int argc,char** argv) { return winlog::Run(argc>1?unsigned(std::atoi(argv[1])):768); }
