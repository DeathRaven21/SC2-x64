#pragma once
#include "MauiDragger.h"
#include "DrawMath.h"
#include "gpg/Rect.h"
#include <functional>
#include <string>

namespace Moho {
class CameraImpl;
class CameraList;
struct WorldCursor;

// Shared by the local player's views. Positions and window bounds are in
// desktop pixels. The host can supply a second window on a dual-head display.
struct WorldPointer {
    struct Point { int x=0,y=0; };
    bool active=false;                                                         // 0x18f5634
    Point saved,delta,center;
    std::function<Point()> read;
    std::function<void(Point)> move;
    std::function<void(bool)> visible;
    std::function<gpg::Rect2i(unsigned)> window;
    bool secondary=false;

    void Capture(const CMauiControl*,bool);                                    // 0xc1e4c0
    void Update();                                                             // 0xc1e690
};

class CameraDragger final : public IMauiDragger {
public:
    using Scroll=std::function<void(draw::Point2,bool)>;
    CameraDragger(WorldPointer&,CMauiControl&,CameraImpl&,draw::Point2,Scroll={}); // 0xc1e700
    ~CameraDragger() override;                                                 // 0xc1e780
    using IMauiDragger::OnMove;
    void OnMove(const MauiEvent&) override;                                    // 0xc1e7e0
    void OnRelease(const MauiEvent&) override;                                 // 0xc1e8d0
    void OnCancel() override;                                                   // 0xc1e890
private:
    void Finish();
    WorldPointer& mPointer;
    CameraImpl& mCamera;
    draw::Point2 mPrevious;
    Scroll mScroll;
    bool mComplete=false;
};

class CMiniMapDragger final : public IMauiDragger {
public:
    using Cursor=std::function<WorldCursor*()>;
    CMiniMapDragger(std::string,CMauiControl&,CameraList&,Cursor);              // 0xc1e930
    using IMauiDragger::OnMove;
    void OnMove(const MauiEvent&) override;                                    // 0xc1e9d0
    void OnRelease(const MauiEvent&) override;                                 // 0xc1eb00
    void OnCancel() override;                                                   // 0xc1eaf0
private:
    std::string mName;
    ScopedWeakPtr<CScriptObject> mControl;
    CameraList& mCameras;
    Cursor mCursor;
};
} // namespace Moho
