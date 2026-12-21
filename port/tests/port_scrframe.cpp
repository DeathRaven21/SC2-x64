#include "../src/moho/ScrDebugWindow.h"
#include "../src/moho/ScriptState.h"
#include "scr_source_host.h"
#include "scr_frame_fixture.h"
extern "C" {
#include <lua.h>
}

namespace scrframe {
using namespace Moho;
static std::unique_ptr<ScrDebugger> debugger;
static ScrDebugWindow* frame;
static std::unique_ptr<ScriptState> script;
static bool running;
static ScrPauseEvent pending;

struct Options : ScrWindowPreferences,ScrBreakpointPreferences {
    int ReadInt(const std::string& key,int fallback) override { return scrframe::ReadInt(key,fallback); }
    void WriteInt(const std::string& key,int n) override { scrframe::WriteInt(key,n); }
    Strings ReadList(const std::string& key,const Strings& empty) override {
        Check(empty.empty());
        return scrframe::ReadList(key);
    }
    void WriteList(const std::string& key,const Strings& list) override { scrframe::WriteList(key,list); }
    bool HasFile() const override { return scrframe::HasFile(); }
    void Save() override { scrframe::Save(); }
};

struct Watch : ScrWatchHost {
    int id=0,column=0;
    void CreateTree(ScrWatchCtrl&,int page,U style,const wchar_t* label) override {
        id=page;column=0;
        Tree(id,style,label);
    }
    void AddColumn(const wchar_t* label,int width,int alignment) override {
        Column(column++,label,alignment,width);
    }
    Item AddRoot(const wchar_t*) override { return 1; }
    void BindActivation(int page) override { Check(page==id); }
    void DeleteChildren(Item) override { TreeDelete(id); }
    Item Append(Item,const std::wstring& label) override {
        if (!Keep(label.c_str())) return ++next;
        ShowValue(0,label.c_str());
        return kept=++next;
    }
    void SetText(Item item,int column,const std::wstring& value) override {
        if (item==kept) ShowValue(column,value.c_str());
    }
    void SortChildren(Item) override { std::putchar('Z'); }
    bool HasChildren(Item) const override { return false; }
    bool Expanded(Item) const override { return false; }
    void Expand(Item) override { std::abort(); }
    void Collapse(Item) override { std::abort(); }
    void DestroyTree() override { next=1;kept=0; }
    Item next=1,kept=0;
};
struct Goto : ScrGotoHost {
    void CreateDialog(ScrGotoDialog&,const ScrWindowSpec&) override {}
    Handle BoxSizer(int) override { return 1; }
    void AddSizer(Handle,Handle,int,int,int) override {}
    Handle CreateControl(Kind,const ScrWindowSpec&) override { return 2; }
    void SetDefault(Handle) override {}
    void AddControl(Handle,Handle,int,int,int) override {}
    void Fit(Handle) override {}
    void SetSizer(Handle,bool) override {}
    WindowPoint Position() override { return {}; }
    std::wstring Value(Handle) override { return std::to_wstring(Line()); }
    int ShowModal() override { return Modal(); }
    void EndModal(int) override {}
    void DestroyDialog() override {}
};
static scrtabs::Host source;
static Goto modal;
static Watch locals,globals;
static void Spec(char tag,const ScrWindowSpec& s) {
    Widget(tag,s.id,s.title,s.position.x,s.position.y,s.size.width,s.size.height,s.style,s.name);
}
struct Host : ScrDebugHost {
    void CreateFrame(ScrDebugWindow& w,const ScrWindowSpec& s) override { frame=&w;Spec('F',s); }
    void DestroyFrame() override { std::putchar('Q'); }
    void Show(bool on) override { Check(on);std::putchar('!'); }
    void Menu(const wchar_t* title,std::initializer_list<MenuItem> items) override {
        scrframe::Menu(title);
        for (auto item:items) Item(item.id,item.label,item.help);
    }
    void InstallMenuBar() override { std::putchar('M'); }
    void CreateToolbar(int id,U style,const wchar_t* name) override { Toolbar(id,style,name); }
    void Tool(const MenuItem& item,const std::wstring& path,int type) override {
        Bitmap(path.c_str(),type);
        Item(item.id,item.label,item.help);
    }
    void ToolSeparator() override { std::putchar('|'); }
    void FindInput(const ScrWindowSpec& s) override { Spec('I',s); }
    void RealizeToolbar() override { std::putchar('T'); }
    void CreateSplitter(Splitter id,const wchar_t* name,int n) override { scrframe::Splitter(id,name,n); }
    void CreateDirectory(const ScrWindowSpec& s,const std::wstring& root,const wchar_t* filter,int index) override {
        Spec('D',s);Directory(root.c_str(),filter,index);
    }
    void BindDirectoryActivation() override { std::putchar('D'); }
    ScrSourceHost& SourceHost() override { return source; }
    void CreateNotebook(const ScrWindowSpec& s) override { Spec('N',s); }
    void CreateStack(const ScrWindowSpec& s) override { Spec('S',s); }
    void StackColumn(int i,const wchar_t* name,int align,int width) override { Column(i,name,align,width); }
    ScrWatchHost& WatchHost(Page page) override { return page==Locals?locals:globals; }
    void AddPage(Page page,const wchar_t* name,bool select,int image) override { scrframe::Page(page,name,select,image); }
    void SetFrameRect(WindowRect r,int flags) override { Rect(r.x,r.y,r.width,r.height,flags);Geometry(); }
    WindowSize ClientSize() override { WindowSize n;Client(n.width,n.height);return n; }
    void Split(Splitter id,int pos) override { scrframe::Split(id,pos); }
    void SetAccelerators(const std::array<Accelerator,8>& entries) override {
        for (auto e:entries) scrframe::Accelerator(e.modifiers,e.key,e.command);
    }
    int ColumnWidth(Page id,int i) override { return Width(id,i); }
    WindowPoint Position() override { WindowPoint p;scrframe::Position(p.x,p.y);return p; }
    void FrameSizeEvent() override { std::putchar('H'); }
    WindowSize Size() override { WindowSize n;scrframe::Size(n.width,n.height);return n; }
    ScrGotoHost& GotoHost() override { return modal; }
    std::wstring FindText() override { return findText; }
    std::wstring DirectorySelection() override { return selection; }
    void ClearStack() override { std::putchar('C'); }
    void InsertFrame(int row,const std::wstring& text) override { StackCell(row,0,text.c_str(),-1); }
    void FrameCell(int row,int col,const std::wstring& text,int image) override { StackCell(row,col,text.c_str(),image); }
    void SetFrameState(int row,int state,int mask) override {
        Check(!row && state==4 && mask==4);std::putchar('R');
    }
    void SetRunning(bool on) override { running=on; }
};
struct Events : ScrPauseHost {
    int NewEventType() override { return 10000; }
    void Post(const ScrPauseEvent& e) override { pending=e; }
    U ThreadId() override { return pauseActive?902:901; }
    Handle CreateEventHandle() override { return 770; }
    void CloseEventHandle(Handle h) override { Check(h==770); }
    bool Wait(Handle h,U delay) override { Check(h==770 && delay==~0u);scrframe::Wait();return true; }
    void Signal(Handle h) override { Check(h==770);std::putchar('!'); }
    bool Pending() override { std::abort(); }
    void Dispatch() override { std::abort(); }
    bool ProcessIdle() override { std::abort(); }
};
static Options options;
static Host host;
static Events events;

static int Trace(lua_State* L) {
    Check(L==script->Get());
    pauseActive=true;
    debugger->Paused()->Pause(L,L,0x33,PausedFile(mode),PausedLine(mode));
    pauseActive=false;
    return 0;
}
static void TraceScript() {
    Check(!script->Run(Script(),"@first.lua") && !lua_gettop(script->Get()));
}
static void Start() {
    script=std::make_unique<ScriptState>();
    lua_register(script->Get(),"Trace",Trace);
}
static void Stop() { script.reset(); }
static void Begin() {
    running=true;
    debugger=std::make_unique<ScrDebugger>(host,events,source,options,options);
    auto& opened=debugger->Show();
    Check(&opened==frame && frame->ThreadId()==901);
    Check(&debugger->Show()==frame);
}
static void End() {
    Check(!debugger->Paused()->Size());
    if (trial%2) frame->ClearWatches();
    debugger.reset();
    frame=nullptr;
}
static void Geometry() {
    frame->OnSash(Host::Vertical,114+trial);
    frame->OnSash(Host::Horizontal,115+trial);
    frame->OnColumnWidth(Host::Stack);
    frame->OnColumnWidth(Host::Locals);
    frame->OnColumnWidth(Host::Globals);
    frame->OnMove();
    frame->OnSize();
    frame->OnClose();
}
static bool Open(const std::string& name) { return frame->Open(name); }
static void Dispatch() { frame->OnPause(pending); }
static void Frame(int index) { frame->OnSelectFrame(index); }
static void Command(int id) { frame->OnCommand(id); }
static void Activate() { frame->OnDirectoryActivation(); }
static void Inspect() { std::printf(" U%u,%u",unsigned(debugger->Paused()->Size()),unsigned(running)); }
} // namespace scrframe

int main(int argc,char** argv) {
    return scrframe::Run(argc>1?unsigned(std::atoi(argv[1])):512);
}
