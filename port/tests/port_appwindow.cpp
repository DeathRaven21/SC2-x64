#include "../src/moho/AppWindow.h"
#include "appwindow_fixture.h"

namespace appwin {
struct Owner : Moho::AppWindow {
    uintptr_t WindowHandle() const override { return Window(); }
};
struct Host : Moho::AppWindowHost {
    bool FormatAvailable(U f) override { return Available(f); }
    bool OpenClipboardFor(Handle owner) override { return Open(U(owner)); }
    void CloseClipboardForApp() override { Close(); }
    Handle GetData(U format) override { return Get(format); }
    bool ClearClipboard() override { return Clear(); }
    bool PublishData(U f,Handle h) override { return Publish(f,U(h)); }
    Handle Allocate(U flags,size_t bytes) override { return appwin::Allocate(flags,U(bytes)); }
    wchar_t* Lock(Handle h) override { return appwin::Lock(U(h)); }
    void Unlock(Handle h) override { appwin::Unlock(U(h)); }
    void Release(Handle h) override { appwin::Release(U(h)); }
    int Dialog(Handle h,const wchar_t* text,const wchar_t* title,U flags) override {
        return Message(U(h),text,title,flags);
    }
};
static Owner mainWindow;
static Host host;
static Moho::AppWindowServices ui(host);
static void Start() {}
static void Bind(bool on) {
    ui.SetMainWindow(on?&mainWindow:nullptr);
    Check((ui.MainWindow()!=nullptr)==on);
}
static std::string Read() { return ui.ClipboardText(); }
static bool Write(const wchar_t* text) { return ui.SetClipboardText(text); }
static bool Show(const char* title,const char* text,bool confirm) {
    if (confirm) return ui.Confirm(title,text);
    ui.Message(title,text);
    return false;
}
} // namespace appwin
int main(int argc,char** argv) {
    using namespace appwin;
    // Native-only failed write lock and null string must free without opening.
    failWriteLock=true;
    if (Write(L"failed") || owned || appwin::open || locked || Write(nullptr)) return 1;
    failWriteLock=false;
    return Run(argc>1?unsigned(std::atoi(argv[1])):2048);
}
