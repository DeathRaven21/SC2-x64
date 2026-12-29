#pragma once
#include "LocalSaveMenus.h"
#include "MauiEvent.h"
#include "UISceneDraw.h"

namespace Moho::ui {
// The simulation keeps the Lua state, launch queue, device and painter.
// This view borrows them until the active world releases its HUD.
class LocalSaveView {
    struct Data;
    std::unique_ptr<Data> data;
    LocalSaveMenus::StatusFrame statusFrame;
public:
    LocalSaveView();
    ~LocalSaveView();
    LocalSaveView(const LocalSaveView&)=delete;
    LocalSaveView& operator=(const LocalSaveView&)=delete;

    // Present a single paused frame before synchronous local save/load work.
    void SetStatusFrame(LocalSaveMenus::StatusFrame present);
    void Initialize(lua_State*,SessionLaunchQueue&,ID3DDeviceResources&,ScenePainter&,int w,int h);
    bool Open(LocalSaveMenus::Write save={},bool campaign=false,LocalSaveMenus::Read read={},bool dlc=false);
    bool Visible() const;
    bool DialogOpen() const;
    bool Captured() const;
    Element* Find(const char*) const;
    Element* Pick(int x,int y) const;
    ListBox* Rows() const;
    void Pointer(EMauiEventType,int x,int y,int key=0,int wheel=0);
    void CancelPointer();
    void Character(int code,unsigned modifiers=0);
    void Confirm(bool accept);
    void Resize(int width,int height);
    bool Draw(PrimBatcher&,const ScenePainter::State&,float elapsed);
    std::string TakeLoad();
    const std::string& LastError() const;
    const std::string& LastSaved() const;
};
} // namespace Moho::ui
