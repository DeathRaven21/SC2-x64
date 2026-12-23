#pragma once
#include "MauiEvent.h"
#include "SelectionDragger.h"
#include "UserWorldView.h"
#include <stdexcept>

namespace Moho {
class SpatialTree;
class SimSaveDriver;
class UIBuildDragger;
class UICommandDragger;
class UICommandGraph;
struct CommandTextures;
struct CommandGhostResources;
struct WorldCursorState;
class SelectionCycle;
class SessionListeners;

struct CategorySelection {
    bool add=false,inView=false,nearest=false,idle=false,goTo=false;
    bool excludeEngineers=false,engineersLast=false,remove=false;
};
namespace draw { struct Camera; struct Box3f; struct Point2; }

struct WorldSelection {
    // The player scene indexes UserEntity pointers. Its layer 0x100 is
    // queried for control-click, independent of camera visibility.
    const SpatialTree* scene=nullptr;                                         // view +0x68
    std::function<std::vector<UserEntity*>()> visibleEntities;                 // camera +0xb4
    bool debugAllowed=false;                                                  // view +0x530
    bool allowFocusChange=false;                                              // view +0x4c8
    bool allowAfterDefeat=false;                                              // view +0x4bf
    const draw::Camera* camera=nullptr;                                       // camera +0x08
    // The scene host supplies the current oriented visual box (+0x2c,
    // refresh 0x9e0e30, +0x114). False means the unit has no visual.
    std::function<bool(const UserUnit&,draw::Box3f&)> bounds;
    std::function<bool(const MauiEvent&)> routeControl;
    std::function<void(bool)> capturePointer;
    static inline bool DebugAltClick=false;                                   // 0x18cad3d
    static inline bool SelectAnything=false;                                  // 0x18cad3e
};

// The view owns the camera and input capture. No native window is required
// when a host supplies the equivalent camera operations and pointer samples.
struct WorldCamera {
    virtual float Distance() const=0;                                         // +0x50
    virtual void Orbit(float x,float y)=0;                                    // +0x70
    virtual void Adjust(float steps)=0;                                       // +0x74
    virtual void Pan(float x,float y)=0;                                      // +0x7c
    virtual void Reset()=0;                                                   // +0x84
    virtual void SetPointer(float x,float y)=0;                               // +0x88
    virtual void Zoom(float steps)=0;                                         // +0x8c
    virtual void SetStickStrength(float value)=0;                              // +0xd8
    virtual void CapturePointer(bool)=0;
    virtual void StopTracking() { throw std::logic_error("camera tracking unavailable"); } // +0x28
    virtual void FocusEntity(UserEntity*,float) { throw std::logic_error("camera focus unavailable"); } // +0x30
    virtual void FocusSelection(const UserSelection&,bool,float,float) {       // +0x34
        throw std::logic_error("camera selection unavailable");
    }
    virtual void FocusBounds(const gpg::AxisAlignedBox&,float) {              // +0x38
        throw std::logic_error("camera bounds unavailable");
    }
protected:
    ~WorldCamera()=default;
};

struct WorldMouseState {
    bool inside=false,turning=false,rotated=false;
    bool space=false,slow=false,alternate=false,blocked=false;
    bool rotateAllowed=true,allowFar=false,resetOnExit=true;
    bool absolute=false,captured=false;
    float maxDistance=125.f;
    float previousX=0,previousY=0;
    int deltaX=0,deltaY=0;
};

struct WorldStickState {
    bool waitLeft=false,waitRight=false;
    bool leftMoving=false,small=true,large=false;
    float low=.1f,high=.7f;
    bool proportional=true,rotate=false,allowRotate=true,invertX=false;
    bool leftTrigger=false,rightTrigger=false,armed=false;
    std::int16_t leftX=0,leftY=0,rightY=0,turnX=0,turnY=0,zoom=0;
    ScopedWeakPtr<UserEntity> focus;
};

// The host owns the visible HUD, minimap tools, and command console.
struct WorldController {
    bool firstBlock=false,secondBlock=false,thirdBlock=false;
    bool secondActive=false,thirdActive=false;
    bool overlayVisible=false,overlaySuppressed=false,overlayAccept=false;
    bool suppressShoulder=false;
    int areaMode=0;
    int acceptDelay=250;
    std::string cue;
    std::function<void()> acceptOverlay,expandSelection,releaseShoulder;
    std::function<void(bool)> holdRightShoulder,rotationChanged;
    std::function<void(const char*)> command;
    std::function<bool()> cycleGroup;
    std::function<bool(unsigned slot,const char* order,unsigned commonCaps)> shortcut;
    bool UseShortcut(unsigned slot,const char* name,ERuleBPUnitCommandCaps,const UserSelection&) const;
    bool OverlayActive() const;                                               // 0xc17880
    bool BlocksCancel() const;                                                // 0xa89d60
};

// The host supplies the world-space hit for the current screen position.
// Capturing the mouse for a gesture belongs to the view which owns the camera.
class UserWorldInput {
public:
    enum class Gesture { Select, SelectSimilar, Camera, Place, Edit, Pan };
    using Capture=std::function<void(Gesture,const MauiEvent&,const WorldOrderEvent&)>;
    UserWorldInput(UserWorldView&,WorldOrderServices&,CScriptObject&);
    ~UserWorldInput();
    UserWorldInput(const UserWorldInput&)=delete;
    UserWorldInput& operator=(const UserWorldInput&)=delete;
    bool Handle(const MauiEvent&,const WorldCursor&);
    void UpdateCursor(WorldCursorState&,draw::Point2);                          // 0xc20e40
    bool Handle(const MauiEvent&,WorldCursorState&);                            // 0xc22548
    void BeginSelection(const MauiEvent&,const WorldCursor&);                  // 0xc107f0
    void CancelSelection();
    void CancelArea();
    UserSelection CurrentSelection() const;
    UserWorldView& View() const { return mView; }
    UserOrderContext& Orders() const { return mOrders; }
    WorldOrderServices& Services() const { return mServices; }
    UICommandGraph& CommandGraph();
    std::shared_ptr<UICommandGraph> ActiveGraph() const;
    std::shared_ptr<UICommandGraph> OpenGraph(const CommandTextures&,unsigned tick,
                                               unsigned hoveredId,CommandGhostResources*);
    void CloseGraph() { mGraph.reset(); }
    void BeginEdit(const MauiEvent&,unsigned commandId);                        // 0xa238b0
    void CancelEdit();                                                         // 0xa23890
    UICommandDragger* EditDrag() const { return mEdit.get(); }
    void BeginBuild(const MauiEvent&);                                       // 0xa22ff0
    void CancelBuild();                                                      // 0xa22fe0
    UIBuildDragger* BuildDrag() const { return mBuild.get(); }
    const SelectionDragger2D* SelectionDrag() const { return mDrag.get(); }  // 0x98d560
    int SelectionKey() const { return mDrag ? mDrag->Key() : 0; }             // 0x98d570
    bool CanFocusArmy(int index) const;                                       // 0xa8c9e0
    void RequestFocusArmy(int index);                                        // 0xa8c980
    bool CanSelect(const UserEntity*) const;                                 // 0xc107a0
    void Click(unsigned modifiers);                                           // 0xc10860
    void DoubleClick(unsigned modifiers);                                     // 0xc10c40
    void SelectVisible(UserUnit&,bool replace,bool add);                       // 0xc10df0
    void SelectByCategory(const char*,const CategorySelection&);              // 0xc12090
    void ExpandCurrentSelection();                                           // 0xc11da0
    bool CycleIdleEngineer();                                                 // 0xc11170
    bool CycleIdleFactory();                                                  // 0xc11780

    enum class Timer { Accept, Context, Trigger };
    WorldCamera* camera=nullptr;
    WorldMouseState mouse;
    WorldStickState stick;
    WorldController pad;
    std::function<void(bool)> leftTrigger;
    std::function<void(Timer,int milliseconds)> startTimer;
    std::function<void(Timer)> stopTimer;
    int contextDelay=250;
    bool areaSelection=false;                                                 // user view +0x4f4
    std::function<void()> cancelArea;
    Capture capture;
    bool repeater=false;
    bool cameraMode=false;
    bool showPatrol=false;
    bool canConvert=false;
    std::string cameraName;
    std::function<std::string(const char*,const char*)> text;

    struct Button {
        int last=0;
        WorldOrderEvent event{WorldCursor{},0};
    };
    Button primary,context,accept,cancel,action,select;
    WorldSelection selection;

    void Pause();                                                              // 0xa89bf0
    void Resume();                                                             // 0xa89ca0
    void RequestPause() { if (!pause.blocked) Pause(); }                       // 0xa89c80
    void RequestResume() { if (!pause.blocked) Resume(); }                     // 0xa89d30

private:
    friend class SelectionDragger2D;
    friend class CUIWorldView;
    UserWorldInput(UserWorldView&,WorldOrderServices&,CScriptObject&,bool attach);
    std::vector<UserEntity*> SelectionCandidates(bool inView) const;
    bool DispatchInput(const MauiEvent&,const WorldCursor&,WorldCursorState*);
    bool HandleSelection(const MauiEvent&);
    bool HandleBuild(const MauiEvent&,const WorldCursor&);
    bool HandleEdit(const MauiEvent&,const WorldCursor&);
    void RestoreEdit();
    WorldCamera& Camera() const;
    void CapturePointer(bool);
    void StopTurning();
    void Motion(const WorldCursor&);
    void Wheel(const MauiEvent&,const WorldCursor&);
    bool Analog(const MauiEvent&);
    void UpdatePatrol(const WorldCursor&);
    void CaptureGesture(Gesture,const MauiEvent&,const WorldOrderEvent&);
    bool IsObserver() const;                                                 // 0xa8c930
    void DisarmTrigger();                                                     // 0xc27040
    void PlayCue();                                                           // 0xc20290
    bool CycleIdle(bool factory);
    void Deselect();                                                          // 0xc11110
    void ToggleTarget(UserEntity*);
    void Shortcut(EMauiJoystickButton);
    bool PressPad(const MauiEvent&,const WorldCursor&);
    bool ReleasePad(const MauiEvent&,const WorldCursor&);
    void StopTimers();                                                        // 0xc28700
    bool ContextMouse(const MauiEvent&,const WorldCursor&);
    bool PressPrimary(const MauiEvent&,const WorldCursor&);
    UserWorldView& mView;
    UserOrderContext& mOrders;
    WorldOrderServices& mServices;
    ScopedWeakPtr<CScriptObject> mControl;
    std::shared_ptr<SelectionDragger2D> mDrag;
    std::shared_ptr<UIBuildDragger> mBuild;
    std::shared_ptr<UICommandGraph> mGraph;
    std::shared_ptr<UICommandDragger> mEdit;
    std::shared_ptr<SelectionCycle> mSelectionCycle;
public:
    struct PauseState {
        int depth=0;                                                           // +0x484
        unsigned beat=0;                                                       // +0x48c
        bool blocked=false;                                                    // +0x4be
        SimSaveDriver* localDriver=nullptr;                                    // borrowed while in local mode
        Broadcaster<bool> changed;                                             // +8
    } pause;
private:
    std::unique_ptr<SessionListeners> mSessionListeners;
};
} // namespace Moho
