#pragma once
#include "ScrFileCtrl.h"

namespace Moho {

// The source controller owns its file hosts. RemovePage detaches a page
// before the matching ScrFileCtrl and host are destroyed.
struct ScrSourceHost {
    virtual ~ScrSourceHost()=default;
    virtual void CreateBook(int id,WindowPoint,WindowSize,std::uint32_t style,const wchar_t* name)=0;
    virtual void DestroyBook()=0;
    virtual std::unique_ptr<ScrFileHost> NewFile()=0;
    virtual void AddPage(ScrFileHost&,const std::wstring& title,bool select,int image)=0;
    virtual int Selection() const=0;
    virtual void SelectPage(int index)=0;
    virtual void RemovePage(int index)=0;
};

class ScrSourceCtrl {
public:
    ScrSourceCtrl(ScrSourceHost&,CVirtualFileSystem&,ScrBreakpoints&);            // 0x4f7600
    ~ScrSourceCtrl();                                                            // 0x4f7720
    ScrSourceCtrl(const ScrSourceCtrl&)=delete;
    ScrSourceCtrl& operator=(const ScrSourceCtrl&)=delete;
    int Count() const { return int(mPages.size()); }
    ScrFileCtrl* At(int index) const;
    ScrFileCtrl* Active() const;
    bool Open(const std::string& path);                                          // 0x4f7770
    void Close(const std::string& path);                                         // 0x4f79a0
    void CloseActive();                                                          // 0x4f7a40
    void Reload();                                                               // 0x4f7aa0
    std::string SelectedName() const;                                            // 0x4f7ae0
    void Find(const std::string& text);
    void FindNext(const std::string& text);
    void FindPrevious(const std::string& text);
    void Goto(int line);                                                         // 0x4f7bd0
    void EnableBreakpoints(bool enabled);                                        // 0x4f7c30
    void RemoveBreakpoint(const std::string& path,int line);
    void ClearBreakpoints();                                                     // 0x4f7cc0
    bool SetCurrent(const std::string& source,int line);                         // 0x4f7d20
    void ClearCurrent();

private:
    int Lookup(const std::string&) const;
    void Remove(int index);
    struct Page {
        std::unique_ptr<ScrFileHost> host;
        std::unique_ptr<ScrFileCtrl> file;
    };
    ScrSourceHost& mHost;
    CVirtualFileSystem& mFileSystem;
    ScrBreakpoints& mBreakpoints;
    std::vector<std::unique_ptr<Page>> mPages;
};

} // namespace Moho
