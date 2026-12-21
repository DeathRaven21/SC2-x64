#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

namespace Moho {

struct AppWindow {
    virtual ~AppWindow()=default;
    virtual std::uintptr_t WindowHandle() const=0;                               // wxWindow slot +0x174
};

// Clipboard memory is measured in bytes. A successful publication passes
// ownership to the host. A read lock exposes a NUL-terminated UTF-16 string.
struct AppWindowHost {
    using Handle=std::uintptr_t;
    virtual ~AppWindowHost()=default;
    virtual bool FormatAvailable(unsigned format)=0;
    virtual bool OpenClipboardFor(Handle owner)=0;
    virtual void CloseClipboardForApp()=0;
    virtual Handle GetData(unsigned format)=0;
    virtual bool ClearClipboard()=0;
    virtual bool PublishData(unsigned format,Handle block)=0;
    virtual Handle Allocate(unsigned flags,std::size_t bytes)=0;
    virtual wchar_t* Lock(Handle block)=0;
    virtual void Unlock(Handle block)=0;
    virtual void Release(Handle block)=0;
    virtual int Dialog(Handle owner,const wchar_t* text,const wchar_t* caption,unsigned flags)=0;
};

class AppWindowServices {
public:
    explicit AppWindowServices(AppWindowHost& host) : mHost(host) {}
    AppWindow* MainWindow() const { return mMain; }                              // 0x523620
    void SetMainWindow(AppWindow* window) { mMain=window; }                      // 0x523630
    std::string ClipboardText() const;                                           // 0x523640
    bool SetClipboardText(const wchar_t* text);                                  // 0x5237a0
    void Message(const char* title,const char* text) const;                      // 0x523860
    bool Confirm(const char* title,const char* text) const;                      // 0x523960
private:
    AppWindowHost::Handle Owner() const { return mMain?mMain->WindowHandle():0; }
    int Dialog(const char* title,const char* text,unsigned flags) const;
    AppWindowHost& mHost;
    AppWindow* mMain=nullptr; // 0x18ca4d8, borrowed
};

} // namespace Moho
