#pragma once
#include "ScrBreakpoints.h"
#include "WindowHost.h"
#include <cstdint>
#include <istream>
#include <memory>

namespace Moho {
struct CVirtualFileSystem;
class ScrFileCtrl;

struct ScrFileLine {
    enum Image { None=-1, Cursor, CursorEnabled, CursorDisabled, Enabled, Disabled };
    ScrFileLine(int line,const std::string& source);                              // 0x4f5e60
    virtual ~ScrFileLine()=default;                                              // 0x4f6010
    Image mImage=None;
    std::string mNumber,mSource;
};

struct ScrRowStyle {
    std::uint32_t foreground,background; // RGB
    int size,family,style,weight;
    bool underline;
    const wchar_t* face;
    int encoding;
};

// The host owns the list control and associated image list. Supply a
// stream factory to exercise the game logic with an in-memory text source.
struct ScrFileHost {
    virtual ~ScrFileHost()=default;
    virtual int CreateList(ScrFileCtrl&,int id,WindowPoint,WindowSize,
                           std::uint32_t style,const wchar_t* name)=0;
    virtual void CreateImages(int width,int height,bool mask,int count)=0;
    virtual void AddImage(const std::wstring& bitmap,int type)=0;
    virtual void SetImages(int kind)=0;
    virtual void InsertColumn(int index,const wchar_t* name,int format,int width)=0;
    virtual void BindBreakpointToggle(int id)=0;
    virtual void DestroyList()=0;
    virtual void SetItemCount(int count)=0;
    virtual int NextItem(int first,int geometry,int mask)=0;
    virtual void SetItemState(int row,int state,int mask)=0;
    virtual void EnsureVisible(int row)=0;
    virtual void Refresh(int row)=0;
    virtual void SetColumnWidth(int index,int width)=0;
    virtual std::unique_ptr<std::istream> OpenText(const std::string& resolved);
};

class ScrFileCtrl {
public:
    ScrFileCtrl(ScrFileHost&,CVirtualFileSystem&,ScrBreakpoints&);                // 0x4f60e0
    ~ScrFileCtrl();                                                              // 0x4f6890
    ScrFileCtrl(const ScrFileCtrl&)=delete;
    ScrFileCtrl& operator=(const ScrFileCtrl&)=delete;
    const std::string& Source() const { return mSource; }
    int Count() const { return int(mLines.size()); }
    int Current() const { return mCurrent; }
    bool Load(const std::string& source);                                        // 0x4f6920
    void Find(const std::string& text);                                          // 0x4f6c20
    void FindNext(const std::string& text);                                      // 0x4f6ca0
    void FindPrevious(const std::string& text);                                  // 0x4f6d40
    void Goto(int line);
    void EnableBreakpoints(bool);                                                // 0x4f6e10
    void RemoveBreakpoint(int line);                                             // 0x4f6e90
    void ClearBreakpoints();
    void Clear();                                                                // 0x4f6f40
    bool SetCurrent(int line);                                                   // 0x4f6f80
    void ClearCurrent();                                                         // 0x4f6ff0
    int Image(int row) const;                                                    // 0x4f7060
    std::wstring Text(int row,int column) const;                                 // 0x4f7080
    ScrRowStyle Style(int row) const;                                            // 0x4f7200
    void Toggle(int row);                                                        // 0x4f73c0
    void OnSize(WindowSize);                                                     // 0x4f7520

private:
    void ApplyBreakpoints();                                                     // 0x4f7550
    void Select(int row);
    void Search(const std::string&,int first,int direction);
    ScrFileHost& mHost;
    CVirtualFileSystem& mFileSystem;
    ScrBreakpoints& mBreakpoints;
    int mCurrent=0;
    std::string mSource;
    std::vector<ScrFileLine> mLines;
};

} // namespace Moho
