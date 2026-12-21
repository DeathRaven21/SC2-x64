#pragma once
#include "Task.h"
#include "WindowHost.h"
#include <vector>

namespace Moho {
class WWinManagedWindow;

struct ManagedWindowHost {
    virtual ~ManagedWindowHost()=default;
    virtual void CreateManaged(WWinManagedWindow&,bool frame,int id,const wchar_t* title,
                               WindowPoint,WindowSize,unsigned style,const wchar_t* name)=0;
    virtual void QueueDestroy(WWinManagedWindow&)=0;
    virtual void DestroyManaged(WWinManagedWindow&)=0;
};

class ManagedWindows {
    friend class WWinManagedWindow;
public:
    ManagedWindows()=default;
    ManagedWindows(const ManagedWindows&)=delete;
    ManagedWindows& operator=(const ManagedWindows&)=delete;
    void Shutdown();                                                           // 0x5249a0
private:
    struct Link : WeakLink {
        explicit Link(WWinManagedWindow&);
        Link(const Link&)=delete;
        Link(Link&&) noexcept;
        ~Link() { UnlinkFromChain(); }
        void Assign(WWinManagedWindow*);
        WWinManagedWindow* Get() const { return mOwner?mWindow:nullptr; }
    private:
        WWinManagedWindow* mWindow=nullptr;
    };
    using Windows=std::vector<Link>;
    void Register(WWinManagedWindow&,bool frame);
    Windows mDialogs,mFrames;
};

// The registry holds weak references. The platform queues destruction and
// owns the actual window lifetime, including any delayed close events.
class WWinManagedWindow {
    friend class ManagedWindows;
public:
    virtual ~WWinManagedWindow();
    WWinManagedWindow(const WWinManagedWindow&)=delete;
    WWinManagedWindow& operator=(const WWinManagedWindow&)=delete;
    bool IsFrame() const { return mFrame; }
protected:
    WWinManagedWindow(ManagedWindows&,ManagedWindowHost&,bool frame,const wchar_t* title,
                      WindowSize,const wchar_t* name);
private:
    ManagedWindowHost& mHost;
    bool mFrame;
    WeakLink* mWeakHead=nullptr;
};

class WWinManagedDialog : public WWinManagedWindow {
public:
    WWinManagedDialog(ManagedWindows&,ManagedWindowHost&,const wchar_t* title,
                      const wchar_t* name);                                    // 0x524ea0
};

class WWinManagedFrame : public WWinManagedWindow {
public:
    WWinManagedFrame(ManagedWindows&,ManagedWindowHost&,const wchar_t* title,
                     WindowSize,const wchar_t* name);                          // 0x525020
};

struct SplashHost {
    using Handle=std::uintptr_t;
    virtual ~SplashHost()=default;
    virtual void RegisterPngHandler()=0;
    virtual Handle LoadBitmap(const char* path,unsigned type)=0;
    virtual Handle ScaleBitmap(Handle bitmap,WindowSize,int depth)=0;
    virtual void ReleaseBitmap(Handle)=0;
    virtual bool GetScreenRect(int& left,int& top,int& right,int& bottom)=0;
    virtual Handle CreateSplash(Handle bitmap,int placement,int timeout,int id,WindowPoint,
                                WindowSize,unsigned style)=0;
    virtual void DestroySplash(Handle)=0;
};

class SplashScreen {
public:
    explicit SplashScreen(SplashHost& host) : mHost(host) {}
    ~SplashScreen() { Close(); }
    SplashScreen(const SplashScreen&)=delete;
    SplashScreen& operator=(const SplashScreen&)=delete;
    void Show(const char* path);                                               // 0x524c30
    void Close();                                                              // 0x524e80
private:
    SplashHost& mHost;
    bool mPng=false;
    SplashHost::Handle mWindow=0;
};

} // namespace Moho
