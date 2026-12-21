#pragma once
#include "ScriptObject.h"
#include "DebugDraw.h"
#include <functional>
#include <memory>
#include <optional>

namespace Moho {
struct ID3DDeviceResources;
struct ID3DTextureSheet;
class PrimitiveBatch;

using CursorSheet=std::shared_ptr<ID3DTextureSheet>;
struct CursorHotspot { int x=0,y=0; };

// The same cursor can target the device or a composited frame. Device
// callbacks are optional so an unshown view never alters a desktop cursor.
struct MauiCursorHost {
    ID3DDeviceResources& resources;
    std::function<void(bool)> display;
    std::function<void(CursorHotspot,const CursorSheet&)> texture;
    bool controller=false;                                                   // 0x18ca540
    bool previous=false;                                                     // 0x1937324
    explicit MauiCursorHost(ID3DDeviceResources& r) : resources(r) {}
};

struct MauiPointer {
    draw::Point2 screen{};
    std::optional<draw::Point2> world;                                         // +0x50c, +0x1c
    bool blocksCancel=false;
    bool alternate=false;                                                    // 0x18ca543
    bool keepVisible=false;                                                  // device +0x14 clear and 0x18ca52b
};

class CMauiCursor final : public CScriptObject {
    MauiCursorHost& mHost;
public:
    CMauiCursor(MauiCursorHost&,const LuaObject&,bool deviceTexture);          // 0x98b5b0
    ~CMauiCursor() override;                                                  // 0x98b670
    static void RegisterReflection();
    gpg::RType* GetClass() const override;
    gpg::RRef GetDerivedObjectRef() override;

    void SetNewTexture(const char* name);                                     // 0x98b720
    void SetColor(unsigned color) { mColor=color; }                           // 0x98b800
    void SetDefaultTexture(const char* name);                                 // 0x98b810
    void SetDeviceVisible(bool);                                              // 0x98b930
    void UseQuadCursor(bool enabled) { mQuad=enabled; }                       // 0x98b950
    void ResetToDefault();                                                   // 0x98b960
    void UpdateDevice(const MauiPointer&);                                     // 0x98b9c0
    void SetVisible(bool);                                                    // 0x98bad0
    void Draw(PrimitiveBatch&,const MauiPointer&,
              const std::function<void(const CursorSheet&)>& bind) const;    // 0x98bae0
    void SetJoystickVisible(bool enabled) { mJoystickVisible=enabled; }        // 0x98bcd0
    void Show() { mVisible=mDirty=true; }                                     // 0x98bce0
    void Hide() { mVisible=false; mDirty=true; }                             // 0x98bcf0
    void SetHotspot(int x,int y) { mHotspot={x,y}; }                         // 0x98b450
    void SetDefaultHotspot(int x,int y) { mDefaultHotspot={x,y}; }           // 0x98b460
    bool IsJoystickCursor() const { return mHost.controller; }

    CursorSheet mTexture,mDefault;                                           // +0x34,+0x3c
    bool mDirty=true,mVisible=true;                                          // +0x44,+0x45
    CursorHotspot mHotspot,mDefaultHotspot;                                  // +0x48,+0x50
    unsigned mColor=0xffffffffu;                                              // +0x58
    bool mJoystickVisible=true;                                              // +0x5c
    draw::Point2 mOffset{};                                                   // +0x60
    bool mDeviceVisible=true,mDeviceTexture,mQuad=false;                      // +0x69..0x6b
};
} // namespace Moho
