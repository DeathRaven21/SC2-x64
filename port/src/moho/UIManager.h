#pragma once
#include "DrawMath.h"
#include "ScopedWeakPtr.h"
#include "ScriptObject.h"
#include "gpg/fastvector.h"
#include "gpg/managed_fastvector.h"
#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace Moho {
class CMauiCursor;
class CommandFeedback;
class EngineStats;
struct MauiPointer;
class CMauiFrame;
class MauiFrameInput;
class UIEventPump;
class UIKeyMap;
class UIState;

// A host lends one client and one containing window per head. The frame
// handler sits above the key handler while that head has a live frame.
struct UIWindow {
    struct Handler {
        enum Kind { Empty,Keys,Frame } kind=Empty;
        MauiFrameInput* input=nullptr;
    };
    std::function<std::pair<int,int>()> clientSize;
    std::function<void(int&,int&)> toClient;
    std::function<void(bool)> capture;
    std::pair<int,int> ClientSize() const {
        return clientSize ? clientSize():std::pair<int,int>{};
    }
    void Push(Handler h) { handlers.push_back(h); }
    Handler Pop() {
        if (handlers.empty()) return {};
        auto h=handlers.back();
        handlers.pop_back();
        return h;
    }
    const std::vector<Handler>& Handlers() const { return handlers; }
private:
    std::vector<Handler> handlers;
};

class IUIManager {
public:
    class FrameList final : public gpg::managed_fastvector_n<std::shared_ptr<CMauiFrame>,2> {
        using Base=gpg::managed_fastvector_n<std::shared_ptr<CMauiFrame>,2>;
    public:
        // 0xa4e720 releases the first head first. A vector destructor
        // can reverse this and run the Lua teardown in the wrong order.
        void clear() {
            for (auto& frame:*this) frame.reset();
            Base::clear();
        }
        void ResetStorage() {
            clear();
            Base::ResetStorage();
        }
        ~FrameList() { clear(); }
    };
    IUIManager()=default;                                                      // 0xa4c3a0
    virtual ~IUIManager()=default;                                              // 0xa4c5b0
    IUIManager(const IUIManager&)=delete;
    IUIManager& operator=(const IUIManager&)=delete;

    const FrameList& Frames() const { return mFrames; }
    CMauiFrame* Frame(unsigned head) const {
        return head<mFrames.size()?mFrames[head].get():nullptr;
    }
    bool HasFrames() const { return !mFrames.empty(); }                        // 0xa4cd80
    lua_State* State() const { return mState; }
    CMauiCursor* Cursor() const;                                               // 0xa4c420
    void SetCursor(CMauiCursor*);                                              // 0xa4cbe0
    const std::string& CursorShader() const { return mShader; }
    void SetCursorShader(const char* name) { mShader=name; }                   // 0xa4cbf0
    draw::Point2 MousePosition() const;                                         // 0xa4c430
    void SetMousePosition(float x,float y) { mMouse={x,y}; }                  // 0xa4cc20
    void SetSkipInterface(bool skip) { mSkip=skip; }                           // 0xa4c450
    bool SkipInterface() const { return mSkip; }                               // 0xa4c460
protected:
    FrameList mFrames;                                                         // +0x08
    ScopedWeakPtr<CScriptObject> mCursor;                                       // +0x28
    lua_State* mState=nullptr;                                                 // +0x30
    std::string mShader="TAlphaBlendLinearSampleNoDepth";                      // +0x34
    draw::Point2 mMouse{};                                                     // +0x50
    bool mSkip=false;                                                          // +0x58
};

class CUIManager final : public IUIManager {
public:
    using Windows=gpg::fastvector_n<UIWindow*,2>;
    CUIManager()=default;                                                      // 0xa4c540
    ~CUIManager() override;                                                    // 0xa4c630
    static CUIManager& Get();                                                  // 0xa4c470
    static CUIManager* Current();                                              // 0xa4c4e0
    static void Destroy();                                                     // 0xa4c4f0

    bool Initialize();                                                        // 0xa4c6d0
    bool Initialize(lua_State* user,UIKeyMap&);
    bool Reset(lua_State*,const UIState&);                                      // 0xa4c7e0
    void Resize(unsigned head,int width,int height,const UIState&);            // 0xa4cba0
    void Advance(float seconds,MauiPointer,CommandFeedback&,EngineStats&);      // 0xa4cd90
    bool OnBeat(const UIState&) const;                                         // 0xa4cfa0
    void Pause(bool);                                                          // 0xa4cfb0
    void ClearChildren(int head);                                              // 0xa4cff0
    void FlushEvents(UIEventPump&);                                          // 0xa4d770
    void RebuildDrawOrder(unsigned head);                                      // 0xa4d220
    int AddWindow(UIWindow* client,UIWindow* parent);                          // 0xa4c700
    const Windows& Clients() const { return mWindows; }
    const Windows& Parents() const { return mParents; }
    void Shutdown();                                                           // 0xa4cc40
    void SetControlsAlpha(float value) { mAlpha=value; }                       // 0xa4d050
    float ControlsAlpha() const;                                               // 0xa4d070
    float Elapsed() const { return mElapsed; }
    bool UseNewUI() const { return true; }                                     // 0xa4d970
    bool UseNewFrontend() const { return true; }                               // 0xa4d980
private:
    Windows mWindows,mParents;                                                 // +0x60,+0x78
    float mAlpha=1;                                                            // +0x90
    float mElapsed=0;                                                          // +0x98
};
} // namespace Moho