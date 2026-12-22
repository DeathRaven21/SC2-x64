#include "UIManager.h"
#include "MauiCursorLua.h"
#include "MauiDragger.h"
#include "MauiFrame.h"
#include "MauiFrameInput.h"
#include "MauiInputCapture.h"
#include "UIKeyMap.h"
#include "UIState.h"
#include "UserLuaConsole.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
bool CUIManager::Initialize() {
    if (HasFrames()) return false;
    return Initialize(UserLuaConsole::Current().Get(),UIKeyMap::Get());
}
bool CUIManager::Initialize(lua_State* user,UIKeyMap& keys) {
    if (HasFrames()) return false;
    mState=user;
    return keys.Initialize(user);
}

bool CUIManager::Reset(lua_State* L,const UIState& state) {
    MAUI_InputCaptures().Clear();
    if (MAUI_GetDragger()) MAUI_SetDragger(nullptr,nullptr,nullptr);
    if (HasFrames()) {
        for (unsigned i=0;i<mWindows.size();++i)
            if (Frame(i)) mWindows[i]->Pop();
        for (auto& frame:mFrames) if (frame) {
            if (MauiFrameInput::HasCapture()) frame->CapturePointer(false);
            frame->Destroy();
        }
        mFrames.ResetStorage();
    }
    if (auto* cursor=Cursor()) {
        // Lua-created cursors transfer their final release to the VM's
        // owner. A host-supplied cursor remains owned by its caller.
        MauiCursorLua::Release(mState,cursor);
        SetCursor(nullptr);
    }
    mState=L;
    if (!L) return true;
    lua_newtable(L);
    lua_setglobal(L,"__EngineStats");
    const unsigned count=unsigned(mWindows.size());
    for (unsigned i=0;i<count;++i) {
        {
            auto frame=MAUI_CreateFrame(L);
            mFrames.InsertRange(mFrames.end(),&frame,&frame+1);
        }
        auto* frame=Frame(i);
        if (!frame) return false;
        frame->mRenderPass=8;
        auto& client=*mWindows[i];
        // The executable takes two separate client-size snapshots.
        int height=client.ClientSize().second;
        int width=client.ClientSize().first;
        frame->SetSize(width,height);
        client.Push({UIWindow::Handler::Frame,&frame->Input()});
        frame->Input().capture=client.capture;
        frame->SetTargetHead(int(i));
    }
    return state.SetupUI();
}

void CUIManager::Resize(unsigned head,int width,int height,const UIState& state) {
    if (auto* frame=Frame(head)) {
        frame->SetSize(width,height);
        state.OnApplicationResize(int(head),width,height);
    }
}
bool CUIManager::OnBeat(const UIState& state) const { return state.OnBeat(); }
void CUIManager::Pause(bool paused) {
    const auto count=mFrames.size();
    for (unsigned i=0;i<count;++i) if (auto* frame=Frame(i)) frame->Pause(paused);
}
void CUIManager::ClearChildren(int head) {
    if (head==-1) {
        const auto count=mFrames.size();
        for (unsigned i=0;i<count;++i) if (auto* frame=Frame(i)) frame->ClearChildren();
    } else if (auto* frame=Frame(unsigned(head))) frame->ClearChildren();
}
void CUIManager::RebuildDrawOrder(unsigned head) {
    if (auto* frame=Frame(head)) frame->RebuildDrawOrder();
}
} // namespace Moho