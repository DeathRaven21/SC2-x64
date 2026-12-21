#include "ScrDebugWindow.h"
#include "Disk.h"
#include "gpg/Str.h"
#include <algorithm>

namespace Moho {
namespace {
using Host=ScrDebugHost;
constexpr char FilesKey[]="Options.Debug.Files";
constexpr char HorizontalKey[]="Windows.Debug.Sash.horizontal";
constexpr char VerticalKey[]="Windows.Debug.Sash.vertical";
constexpr const char* Columns[3][3]={
    {"Windows.Debug.Watch.Stack.source","Windows.Debug.Watch.Stack.block","Windows.Debug.Watch.Stack.line"},
    {"Windows.Debug.Watch.Local.name","Windows.Debug.Watch.Local.type","Windows.Debug.Watch.Local.value"},
    {"Windows.Debug.Watch.Global.name","Windows.Debug.Watch.Global.type","Windows.Debug.Watch.Global.value"},
};
std::wstring Wide(const std::string& s) { return gpg::STR_Utf8ToWide(s.c_str()); }
std::string Narrow(const std::wstring& s) { return gpg::STR_WideToUtf8(s.c_str()); }
}

ScrDebugWindow& ScrDebugger::Show() {
    if (!mWindow) {
        const auto thread=mEvents.ThreadId();
        mPoints.Load();
        mPaused=std::make_unique<ScrPauseQueue>(mEvents,thread);
        mWindow=std::make_unique<ScrDebugWindow>(mHost,mEvents,mFiles,mPoints,*mPaused,mOptions,mLists);
        mHost.Show(true);
    }
    return *mWindow;
}

ScrDebugWindow::ScrDebugWindow(ScrDebugHost& host,ScrPauseHost& events,CVirtualFileSystem& files,
        ScrBreakpoints& points,ScrPauseQueue& paused,ScrWindowPreferences& options,ScrBreakpointPreferences& lists)
    : mHost(host),mFiles(files),mPoints(points),mPaused(paused),mOptions(options),mLists(lists) {
    host.CreateFrame(*this,{-1,L"Debugger",{},{},0x20400e40,L"ScrDebugWindow"});
    try {
        mThreadId=events.ThreadId();
        CreateMenus();
        CreateTools();
        CreatePanes();
        RestoreLayout();
        mCreating=false;
        RestoreFiles();
    } catch (...) {
        mGlobals.reset();
        mLocals.reset();
        mSource.reset();
        host.DestroyFrame();
        throw;
    }
}

ScrDebugWindow::~ScrDebugWindow() {
    mGlobals.reset();
    mLocals.reset();
    mSource.reset();
    mHost.DestroyFrame();
}

void ScrDebugWindow::CreateMenus() {
    constexpr Host::MenuItem separator{-1,L"",L""};
    mHost.Menu(L"File",{
        {Close,L"Close",L"Close source file"},
        {CloseAll,L"Close All",L"Close all files"},
        {Reload,L"Reload All",L"Reload all source file"}
    });
    mHost.Menu(L"View",{{Goto,L"Goto",L"Goto line number"}});
    mHost.Menu(L"Debug",{
        {Step,L"Step",L"Step execution"},
        {Resume,L"Resume",L"Resume execution"},
        separator,
        {Enable,L"Enable breakpoints",L"Enable all breakpoints"},
        {Disable,L"Disable breakpoints",L"Disable all breakpoints"},
        separator,
        {Clear,L"Clear breakpoints",L"Clear all breakpoints"}
    });
    mHost.InstallMenuBar();
}

void ScrDebugWindow::CreateTools() {
    mHost.CreateToolbar(-1,0x200024,L"toolbar");
    auto tool=[&](Host::MenuItem item,const char* name) {
        const auto path=std::string("/coderes/engine/dbg_tool_")+name+".bmp";
        mHost.Tool(item,Wide(mFiles.Resolve(path.c_str())),1);
    };
    tool({Resume,L"Resume",L"Resume execution"},"resume");
    tool({Step,L"Step",L"Step into"},"step");
    mHost.ToolSeparator();
    tool({Enable,L"Enable",L"Enable all breakpoints"},"enablebreakpoints");
    tool({Disable,L"Disable",L"Disable all breakpoints"},"disablebreakpoints");
    mHost.ToolSeparator();
    tool({Clear,L"Clear",L"Clear breakpoints"},"clearbreakpoints");
    mHost.ToolSeparator();
    mHost.FindInput({1001,L"",{},{196,-1},0,L"text"});
    tool({Find,L"Find",L"Find"},"find");
    tool({Next,L"Next",L"Find Next"},"findnext");
    tool({Previous,L"Previous",L"Find Previous"},"findprev");
    mHost.RealizeToolbar();
}

void ScrDebugWindow::CreatePanes() {
    mHost.CreateSplitter(Host::Horizontal,L"splitter",8);
    mHost.CreateSplitter(Host::Vertical,L"splitter",8);
    mHost.CreateDirectory({201,L"",{},{},0,L"treeCtrl"},Wide(mFiles.Resolve("/")),
                          L"Script files (*.lua)|*.lua",0);
    mSource=std::make_unique<ScrSourceCtrl>(mHost.SourceHost(),mFiles,mPoints);
    mHost.CreateNotebook({-1,L"",{},{},0x90,L"notebook"});
    mHost.CreateStack({Host::Stack,L"",{},{},0x20,L"wxListCtrl"});
    mHost.AddPage(Host::Stack,L"Stack",false,-1);
    mHost.StackColumn(0,L"Source",0,mOptions.ReadInt(Columns[0][0],196));
    mHost.StackColumn(1,L"Function",0,mOptions.ReadInt(Columns[0][1],96));
    mHost.StackColumn(2,L"Line",1,mOptions.ReadInt(Columns[0][2],64));
    auto watch=[&](Page page,const wchar_t* label) {
        const auto& keys=Columns[page-Host::Stack];
        std::array<int,3> widths;
        widths[2]=mOptions.ReadInt(keys[2],128);
        widths[1]=mOptions.ReadInt(keys[1],64);
        widths[0]=mOptions.ReadInt(keys[0],96);
        auto tree=std::make_unique<ScrWatchCtrl>(mHost.WatchHost(page),page,widths);
        mHost.AddPage(page,label,false,-1);
        return tree;
    };
    mLocals=watch(Host::Locals,L"Locals");
    mGlobals=watch(Host::Globals,L"Globals");
    mHost.BindDirectoryActivation();
}

void ScrDebugWindow::RestoreLayout() {
    const int height=mOptions.ReadInt("Windows.Debug.height",-1);
    const int width=mOptions.ReadInt("Windows.Debug.width",-1);
    const int y=mOptions.ReadInt("Windows.Debug.y",-1);
    const int x=mOptions.ReadInt("Windows.Debug.x",-1);
    mHost.SetFrameRect({x,y,width,height},3);
    const auto client=mHost.ClientSize();
    mHost.Split(Host::Horizontal,mOptions.ReadInt(HorizontalKey,int(float(client.height)*0.8f)));
    mHost.Split(Host::Vertical,mOptions.ReadInt(VerticalKey,int(float(client.width)*0.25f)));
    mHost.SetAccelerators({{
        {2,0x159,Close},{2,'G',Goto},{0,0x15a,Resume},{0,0x15f,Step},
        {6,0x15e,Clear},{0,0x158,Next},{4,0x158,Previous},{2,'R',Reload}
    }});
}

void ScrDebugWindow::RestoreFiles() {
    const auto files=mLists.ReadList(FilesKey,{});
    // Retain duplicates in the saved list. The source notebook itself
    // selects the existing page when asked to open a duplicate.
    for (const auto& path:files)
        if (mSource->Open(path)) mOpen.push_back(path);
    if (mOpen.size()!=files.size()) SaveFiles();
}
void ScrDebugWindow::SaveFiles() {
    mLists.WriteList(FilesKey,mOpen);
    if (mLists.HasFile()) mLists.Save();
}

bool ScrDebugWindow::Open(const std::string& path) {
    if (!mSource->Open(path)) return false;
    if (std::find(mOpen.begin(),mOpen.end(),path)==mOpen.end()) {
        mOpen.push_back(path);
        SaveFiles();
    }
    return true;
}
void ScrDebugWindow::CloseSelected() {
    auto name=mSource->SelectedName();
    mSource->CloseActive();
    mOpen.erase(std::remove(mOpen.begin(),mOpen.end(),name),mOpen.end());
    SaveFiles();
}

void ScrDebugWindow::OnPause(const ScrPauseEvent& event) {
    if (!Open(event.source) || !mSource->SetCurrent(event.source,event.line)) {
        mPaused.Resume();
        return;
    }
    mHost.ClearStack();
    std::vector<ScrActivation> frames;
    SCR_CallStack(mPaused,frames,&mFiles);
    int row=0;
    for (const auto& frame:frames) {
        mHost.InsertFrame(row,Wide(frame.mSource));
        mHost.FrameCell(row,1,Wide(frame.mName),-1);
        mHost.FrameCell(row,2,std::to_wstring(frame.mLine),-1);
        ++row;
    }
    if (row) mHost.SetFrameState(0,4,4);
    RefreshLocals(0);
    std::vector<ScrWatch> globals;
    SCR_Globals(mPaused,globals);
    mGlobals->Refresh(globals);
    mHost.SetRunning(false);
}

void ScrDebugWindow::OnSelectFrame(int level) {
    std::vector<ScrActivation> frames;
    SCR_CallStack(mPaused,frames,&mFiles);
    if (level<0 || size_t(level)>=frames.size()) return;
    const auto& frame=frames[level];
    Open(frame.mSource);
    mSource->SetCurrent(frame.mSource,frame.mLine);
    RefreshLocals(level);
}
void ScrDebugWindow::RefreshLocals(int level) {
    std::vector<ScrWatch> locals;
    SCR_Locals(mPaused,level,locals);
    mLocals->Refresh(locals);
}
void ScrDebugWindow::ClearWatches() {
    mLocals->Clear();
    mGlobals->Clear();
}
void ScrDebugWindow::OnDirectoryActivation() {
    Open(mFiles.ToVirtual(Narrow(mHost.DirectorySelection()).c_str()));
}

void ScrDebugWindow::OnCommand(int id) {
    switch (id) {
    case Close: CloseSelected(); break;
    case CloseAll:
        while (!mSource->SelectedName().empty()) CloseSelected();
        break;
    case Reload: mSource->Reload(); break;
    case Goto: {
        ScrGotoDialog dialog(mHost.GotoHost(),mOptions);
        if (auto line=dialog.ShowModal()) mSource->Goto(*line);
        break;
    }
    case Find:
        mFind=Narrow(mHost.FindText());
        if (!mFind.empty()) mSource->Find(mFind);
        break;
    case Next: if (!mFind.empty()) mSource->FindNext(mFind); break;
    case Previous: if (!mFind.empty()) mSource->FindPrevious(mFind); break;
    case Step: case Resume:
        mSource->ClearCurrent();
        mLocals->Clear();
        if (id==Step) mPaused.Step();
        else mPaused.Resume();
        mHost.SetRunning(true);
        break;
    case Enable: case Disable:
        mSource->EnableBreakpoints(id==Enable);
        mPoints.EnableAll(id==Enable);
        break;
    case Clear:
        mSource->ClearBreakpoints();
        mPoints.Clear();
        break;
    }
}

void ScrDebugWindow::OnSash(Splitter id,int position) {
    if (!mCreating) mOptions.WriteInt(id==Host::Vertical?VerticalKey:HorizontalKey,position);
}
void ScrDebugWindow::OnColumnWidth(Page page) {
    if (mCreating || page<Host::Stack || page>Host::Globals) return;
    const auto& keys=Columns[page-Host::Stack];
    for (int i=0;i<3;++i) mOptions.WriteInt(keys[i],mHost.ColumnWidth(page,i));
}
void ScrDebugWindow::OnMove() {
    if (mCreating) return;
    mOptions.WriteInt("Windows.Debug.x",mHost.Position().x);
    mOptions.WriteInt("Windows.Debug.y",mHost.Position().y);
}
void ScrDebugWindow::OnSize() {
    mHost.FrameSizeEvent();
    if (mCreating) return;
    mOptions.WriteInt("Windows.Debug.width",mHost.Size().width);
    mOptions.WriteInt("Windows.Debug.height",mHost.Size().height);
}

} // namespace Moho
