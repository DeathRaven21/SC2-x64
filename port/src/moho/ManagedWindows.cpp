#include "ManagedWindows.h"
#include <algorithm>

namespace Moho {

ManagedWindows::Link::Link(WWinManagedWindow& window) { Assign(&window); }
ManagedWindows::Link::Link(Link&& from) noexcept {
    Assign(from.Get());
    from.Assign(nullptr);
}
void ManagedWindows::Link::Assign(WWinManagedWindow* window) {
    Set(window?&window->mWeakHead:nullptr);
    mWindow=window;
}

void ManagedWindows::Register(WWinManagedWindow& window,bool frame) {
    auto& list=frame?mFrames:mDialogs;
    for (auto& item:list) {
        if (!item.Get()) {
            item.Assign(&window);
            return;
        }
    }
    list.emplace_back(window);
}

void ManagedWindows::Shutdown() {
    for (auto* list:{&mDialogs,&mFrames}) {
        for (std::size_t i=0;i<list->size();++i) {
            // An earlier destruction can leave a hole in either list.
            auto* w=(*list)[i].Get();
            if (!w) continue;
            w->mHost.QueueDestroy(*w);
            // A callback may have destroyed w or registered other windows.
            (*list)[i].Assign(nullptr);
        }
    }
}

WWinManagedWindow::WWinManagedWindow(ManagedWindows& windows,ManagedWindowHost& host,bool frame,
                                     const wchar_t* title,WindowSize size,const wchar_t* name)
    : mHost(host),mFrame(frame) {
    mHost.CreateManaged(*this,frame,-1,title,{},size,frame?0x20400e40u:0x20000840u,name);
    try {
        windows.Register(*this,frame);
    } catch (...) {
        mHost.DestroyManaged(*this);
        throw;
    }
}

WWinManagedWindow::~WWinManagedWindow() {
    WEAK_InvalidateAll(mWeakHead);
    mHost.DestroyManaged(*this);
}

WWinManagedDialog::WWinManagedDialog(ManagedWindows& windows,ManagedWindowHost& host,
                                     const wchar_t* title,const wchar_t* name)
    : WWinManagedWindow(windows,host,false,title,{},name) {}
WWinManagedFrame::WWinManagedFrame(ManagedWindows& windows,ManagedWindowHost& host,
                                  const wchar_t* title,WindowSize size,const wchar_t* name)
    : WWinManagedWindow(windows,host,true,title,size,name) {}

void SplashScreen::Show(const char* path) {
    if (!mPng) {
        mHost.RegisterPngHandler();
        mPng=true;
    }
    Close();
    struct Bitmap {
        SplashHost& host;
        SplashHost::Handle value;
        ~Bitmap() { if (value) host.ReleaseBitmap(value); }
    };
    Bitmap original{mHost,mHost.LoadBitmap(path,15)};
    if (!original.value) return;
    WindowSize size{1024,768};
    int left,top,right,bottom;
    if (mHost.GetScreenRect(left,top,right,bottom)) {
        size.width=std::min(int(unsigned(right)-unsigned(left)),1600);
        // 0x524d50 subtracts bottom from top and applies a lower bound.
        size.height=std::max(int(unsigned(top)-unsigned(bottom)),1200);
    }
    Bitmap scaled{mHost,mHost.ScaleBitmap(original.value,size,-1)};
    mWindow=mHost.CreateSplash(scaled.value,2,0,-1,{},size,0x02008000);
}

void SplashScreen::Close() {
    if (mWindow) mHost.DestroySplash(mWindow);
    mWindow=0;
}

} // namespace Moho
