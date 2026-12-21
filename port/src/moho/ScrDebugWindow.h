#pragma once
#include "ScrGotoDialog.h"
#include "ScrPause.h"
#include "ScrSourceCtrl.h"
#include "ScrWatchCtrl.h"
#include <initializer_list>

namespace Moho {

class ScrDebugWindow;

// The frame owns its native wx controls. A host must keep the nested
// adapters alive until DestroyFrame, including during construction callbacks.
struct ScrDebugHost {
    enum Page { Stack=301, Locals=302, Globals=303 };
    enum Splitter { Vertical=101, Horizontal=102 };
    struct MenuItem { int id; const wchar_t *label,*help; };
    struct Accelerator { int modifiers,key,command; };

    virtual ~ScrDebugHost()=default;
    virtual void CreateFrame(ScrDebugWindow&,const ScrWindowSpec&)=0;
    virtual void DestroyFrame()=0;
    virtual void Show(bool)=0;
    virtual void Menu(const wchar_t* title,std::initializer_list<MenuItem> items)=0;
    virtual void InstallMenuBar()=0;
    virtual void CreateToolbar(int id,std::uint32_t style,const wchar_t* name)=0;
    virtual void Tool(const MenuItem&,const std::wstring& bitmap,int bitmapType)=0;
    virtual void ToolSeparator()=0;
    virtual void FindInput(const ScrWindowSpec&)=0;
    virtual void RealizeToolbar()=0;
    virtual void CreateSplitter(Splitter id,const wchar_t* name,int minimumPane)=0;
    virtual void CreateDirectory(const ScrWindowSpec&,const std::wstring& root,
                                 const wchar_t* filter,int filterIndex)=0;
    virtual void BindDirectoryActivation()=0;
    virtual ScrSourceHost& SourceHost()=0;
    virtual void CreateNotebook(const ScrWindowSpec&)=0;
    virtual void CreateStack(const ScrWindowSpec&)=0;
    virtual void StackColumn(int column,const wchar_t* label,int alignment,int width)=0;
    virtual ScrWatchHost& WatchHost(Page)=0;
    virtual void AddPage(Page,const wchar_t* title,bool select,int image)=0;
    virtual void SetFrameRect(WindowRect,int flags)=0;
    virtual WindowSize ClientSize()=0;
    // Horizontal splits the nested vertical splitter from the notebook.
    // Vertical splits the directory from the source pages.
    virtual void Split(Splitter id,int position)=0;
    virtual void SetAccelerators(const std::array<Accelerator,8>&)=0;

    virtual int ColumnWidth(Page,int column)=0;
    virtual WindowPoint Position()=0;
    virtual void FrameSizeEvent()=0;
    virtual WindowSize Size()=0;
    virtual ScrGotoHost& GotoHost()=0;
    virtual std::wstring FindText()=0;
    virtual std::wstring DirectorySelection()=0;
    virtual void ClearStack()=0;
    virtual void InsertFrame(int row,const std::wstring& source)=0;
    virtual void FrameCell(int row,int column,const std::wstring& text,int image)=0;
    virtual void SetFrameState(int row,int state,int mask)=0;
    virtual void SetRunning(bool)=0; // optional game UI flag [0x18ca588]+0x1d
};

class ScrDebugWindow {
public:
    using Page=ScrDebugHost::Page;
    using Splitter=ScrDebugHost::Splitter;
    enum Command {
        Close=101,CloseAll=102,Reload=103,Goto=201,
        Step=301,Resume=302,Enable=303,Disable=304,Clear=305,
        Find=1002,Next=1003,Previous=1004
    };

    ScrDebugWindow(ScrDebugHost&,ScrPauseHost&,CVirtualFileSystem&,ScrBreakpoints&,
                   ScrPauseQueue&,ScrWindowPreferences&,ScrBreakpointPreferences&); // 0x4f0700
    ~ScrDebugWindow();                                                             // 0x4f30f0
    ScrDebugWindow(const ScrDebugWindow&)=delete;
    ScrDebugWindow& operator=(const ScrDebugWindow&)=delete;
    std::uint32_t ThreadId() const { return mThreadId; }
    bool Open(const std::string& path);                                            // 0x4f3160
    // Event table 0x1528090. The command and control IDs overlap.
    void OnPause(const ScrPauseEvent&);                                            // 0x4f3280
    void OnCommand(int id);                                                        // 0x4f36b0..0x4f3cf0
    void OnSelectFrame(int level);                                                 // 0x4f3cf0
    void OnDirectoryActivation();                                                  // 0x4f3de0
    void OnSash(Splitter,int position);                                            // 0x4f3f00, 0x4f3fa0
    void OnColumnWidth(Page);                                                      // 0x4f4040, 0x4f41a0, 0x4f4300
    void OnMove();                                                                 // 0x4f4460
    void OnSize();                                                                 // 0x4f4580
    void OnClose() {}                                                              // 0x4f46a0
    // Release retained VM references before the application closes that VM.
    void ClearWatches();
private:
    void CreateMenus();
    void CreateTools();
    void CreatePanes();
    void RestoreLayout();
    void RestoreFiles();
    void SaveFiles();
    void CloseSelected();
    void RefreshLocals(int level);
    ScrDebugHost& mHost;
    CVirtualFileSystem& mFiles;
    ScrBreakpoints& mPoints;
    ScrPauseQueue& mPaused;
    ScrWindowPreferences& mOptions;
    ScrBreakpointPreferences& mLists;
    bool mCreating=true;
    std::uint32_t mThreadId=0;
    std::unique_ptr<ScrSourceCtrl> mSource;
    std::unique_ptr<ScrWatchCtrl> mLocals,mGlobals;
    std::string mFind;
    std::vector<std::string> mOpen;
};

// One instance per application. Repeated calls to Show reuse the live
// frame and do not load preferences or show the window a second time.
class ScrDebugger {
public:
    ScrDebugger(ScrDebugHost& host,ScrPauseHost& events,CVirtualFileSystem& files,
                ScrWindowPreferences& options,ScrBreakpointPreferences& lists)
        : mHost(host),mEvents(events),mFiles(files),mOptions(options),mLists(lists),mPoints(lists) {}
    ScrDebugWindow& Show();                                                        // 0x4e8cc0
    ScrBreakpoints& Breakpoints() { return mPoints; }
    ScrPauseQueue* Paused() const { return mPaused.get(); }
private:
    ScrDebugHost& mHost;
    ScrPauseHost& mEvents;
    CVirtualFileSystem& mFiles;
    ScrWindowPreferences& mOptions;
    ScrBreakpointPreferences& mLists;
    ScrBreakpoints mPoints;
    std::unique_ptr<ScrPauseQueue> mPaused;
    std::unique_ptr<ScrDebugWindow> mWindow;
};

} // namespace Moho
