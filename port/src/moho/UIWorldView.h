#pragma once
#include "CameraList.h"
#include "UserWorldCursor.h"
#include "ViewportLayout.h"
#include "ViewportList.h"
#include "ViewportOrders.h"
#include "WorldViewFrame.h"
#include "WorldViewGestures.h"

namespace Moho {
class CUIWorldView;
namespace draw { struct PlacementCache; }

// A player lends the map, camera registry, input services and display list
// until all its world controls have been destroyed.
struct WorldViewSession {
    WorldViewSession(UserOrderContext& o,WorldOrderServices& s,CameraList& c,draw::ViewportList& v)
        : orders(o),services(s),cameras(c),views(v) {}
    UserOrderContext& orders;
    WorldOrderServices& services;
    CameraList& cameras;
    draw::ViewportList& views;
    UserFrameReceiver* receiver=nullptr;
    WorldCursor current;                                                       // session +0x50c
    WorldPointer pointer;
    WorldViewPanel panel;
    draw::CommandGraphSession graphs;
    const MauiKeyInput* keys=nullptr;
    GameTimeSource::Sample time;
    std::function<int(const char*,int fallback)> preference;
    std::function<void()> clearEconomyLabels;
    std::function<void(const char*)> command;
    std::function<void(CUIWorldView&)> setup;

    struct Timer {
        virtual ~Timer()=default;
        virtual void Start(int milliseconds)=0;
        virtual void Stop()=0;
    };
    std::function<std::unique_ptr<Timer>(CUIWorldView&,WorldViewPad::Timer)> newTimer;
    CUIWorldView* primary=nullptr;                                             // 0x18f3b28
    CUIWorldView* mini=nullptr;                                                // 0x18f3dac
    bool pauseCallback=false;                                                  // 0x18f24c8
    void Pause(bool);
};

class CUIWorldView final : public CMauiControl, public draw::ViewportIndicators {
public:
    CUIWorldView(const LuaObject&,CMauiControl&,WorldViewSession&,const char* name,
                 int priority,bool minimap,const char* track);                 // 0xc1ebb0
    ~CUIWorldView() override;                                                  // 0xc20000
    static void RegisterReflection();
    static bool LoadInputSettings(lua_State*,UserWorldInput&);
    static void ApplyInputSettings(UserWorldInput&);
    gpg::RType* GetClass() const override;                                      // 0xc1d140
    gpg::RRef GetDerivedObjectRef() override;                                   // 0xc1d160

    void Draw(PrimitiveBatch&,unsigned) override;
    void SetHidden(bool) override;
    bool HandleEvent(const MauiEvent&) override;
    bool ShowConvertToPatrolCursor() const { return input.canConvert; }          // 0xc1d180
    void SetHighlightEnabled(bool value) { cursor.allowTargets=value; }          // 0xc1d1c0
    void EnableResourceRendering(bool value) { drawResources=value; }           // 0xc1d1d0
    bool IsResourceRenderingEnabled() const { return drawResources; }            // 0xc1d1e0
    void SetSimIsEnding() {                                                     // 0xc1d1f0
        pad.disabled=true;
        CurrentCamera().MarkDestroyed();
    }
    bool IsSimEnding() const { return pad.disabled; }                            // 0xc1d210
    void SetMFDMovieIsPlaying(bool value) { moviePlaying=value; }                // 0xc1d220
    void CameraReset();
    void OnFrame(float) override;
    void UpdateView() override;
    void PrepareView() override;
    void DrawOrders(std::uintptr_t context,float fraction,float elapsed);
    void Timeout(unsigned id) { pad.Timeout(CurrentCamera(),id); }

    WorldViewSession& session;
    int priority;                                                              // +0x174
    UserWorldView world;
    UserWorldInput input;
    WorldCursorState cursor;
    draw::ViewportLayout layout;
    WorldViewPad pad;
    WorldViewFrame update;
    WorldViewGestures gestures;
    bool moviePlaying=false;                                                   // +0x8b6
    draw::OrderVisibility orders;
    draw::ViewportOrderTarget* target=nullptr;
    std::unique_ptr<draw::PlacementCache> placement;
private:
    void ReplaceCamera(CameraImpl*);                                         // 0xc2b000
    void RefreshInput();
    void Capture(UserWorldInput::Gesture,const MauiEvent&,const WorldOrderEvent&);
    void Stop();
    std::unique_ptr<IMauiDragger> mCapture;
    std::unique_ptr<WorldViewSession::Timer> mTimers[4];
};
} // namespace Moho
