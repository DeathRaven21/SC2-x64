#include "UIManager.h"
#include "MauiCursor.h"
#include "MauiFrame.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
CUIManager* current=nullptr;                                                   // 0x18ca5d0
std::unique_ptr<CUIManager> manager;
}

CMauiCursor* IUIManager::Cursor() const { return static_cast<CMauiCursor*>(mCursor.Get()); }
void IUIManager::SetCursor(CMauiCursor* cursor) { mCursor.Set(cursor); }        // 0xa4e380
draw::Point2 IUIManager::MousePosition() const {
    return {gpg::LoadX87(mMouse.x),gpg::LoadX87(mMouse.y)};
}

CUIManager::~CUIManager() {
    // Frame destruction can call Lua and read the active controller.
    Shutdown();
    if (current==this) current=nullptr;
}
CUIManager& CUIManager::Get() {
    if (!current) {
        manager=std::make_unique<CUIManager>();
        current=manager.get();
    }
    return *current;
}
CUIManager* CUIManager::Current() { return current; }
void CUIManager::Destroy() { manager.reset(); }
float CUIManager::ControlsAlpha() const { return gpg::LoadX87(mAlpha); }

int CUIManager::AddWindow(UIWindow* client,UIWindow* parent) {
    if (!client) return -1;
    mWindows.InsertRange(mWindows.end(),&client,&client+1);                    // 0xa4e770
    mParents.InsertRange(mParents.end(),&parent,&parent+1);
    int head=int(mWindows.size())-1;
    client->Push({UIWindow::Handler::Keys});
    return head;
}

void CUIManager::Shutdown() {
    if (HasFrames()) {
        for (unsigned i=0;i<mWindows.size();++i)
            if (Frame(i) && mWindows[i]) mWindows[i]->Pop();
        for (auto& frame:mFrames) if (frame) frame->Destroy();
        mFrames.ResetStorage();
    }
    for (auto* window:mWindows) if (window) window->Pop();
    mWindows.ResetStorage();
    mParents.ResetStorage();
    mState=nullptr;
}
} // namespace Moho