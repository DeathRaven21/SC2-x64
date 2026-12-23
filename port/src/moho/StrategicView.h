#pragma once
#include "LuaBinder.h"
#include "UserOrder.h"
#include <optional>

namespace Moho {
struct MauiEvent;

// Strategic-view controls are indexed by the original clump number. The
// scene host supplies the two layers and the widget operations. Membership
// and the two enable flags belong to the user view.
struct StrategicLayer {
    bool visible=false,notify=false;                                          // +0x24, +0x25
};

struct StrategicClump {
    mutable UserSelection units; // 0x9ca620 drops expired links during traversal.
    unsigned id;                                                              // +0x1c
    const UserEntity* builder=nullptr;                                          // +0x20, identity only
    bool visible=true;                                                        // +0x0c
    bool highlighted=false;                                                   // +0x10 widget, +0x84

    int screenX=0,screenY=0;                                                   // +0x28, +0x2c
    int hover=0;                                                              // +0x10 widget, +0x9c

    StrategicClump(UserSelection members={},unsigned number=0)
        : units(std::move(members)),id(number) {}
    StrategicClump(const StrategicClump&);                                    // 0xc18720
    StrategicClump& operator=(const StrategicClump&);                         // 0xc18be0
    void Prune() const;

    bool Contains(const UserUnit&) const;                                     // 0xc161f0
    unsigned ReadyCount() const;                                              // 0xc16410
    bool AllReadySelected(const UserSelection&) const;                        // 0xc16220
    bool Matches(const UserSelection&,bool exact) const;                       // 0xc160e0
};

class StrategicView {
public:
    enum class Change { Create, Count, Visibility, Destroy, Highlight, Unhighlight, Refresh };
    explicit StrategicView(UserOrderContext* session=nullptr) : session(session) {}
    bool Active() const { return mActive; }
    bool Requested() const { return mRequested; }
    const std::vector<StrategicClump>& Clumps() const { return mClumps; }
    void Enable(bool);                                                         // 0xc179b0
    void SetActive(bool);                                                      // 0xc16b60
    void HideBackground();                                                     // 0xc17a80

    bool Eligible(const UserUnit&) const;                                     // 0xc16e50
    void Issued(UserSelection&);                                               // 0xc16fd0
    void Created(UserUnit&);                                                   // 0xc17510
    void Removed(UserUnit&);                                                   // 0xc17630

    void Select(unsigned id,bool additive,bool gamepad);                       // 0xc16d00
    void Deselect(unsigned id,bool gamepad);                                   // 0xc16d50
    void UpdateHighlights(const UserSelection&,bool gamepad);                 // 0xc176c0

    StrategicClump* Find(unsigned id);
    const StrategicClump* Nearest(int x,int y) const;                          // 0xc177a0
    void SelectVisible(int width,int height,bool gamepad);                     // 0xc16d80
    void ClearHover();                                                         // 0xc16e00
    using TriggerSample=std::function<std::optional<unsigned char>()>;
    bool HandleClick(unsigned id,const MauiEvent&,bool gamepad,
                     const TriggerSample& trigger={});                         // 0xc179d0

    UserOrderContext* session=nullptr;                                         // 0x18ca63c
    StrategicLayer *foreground=nullptr,*background=nullptr;                     // 0x18f4e2c,0x18f4e30
    bool fading=false,showClumps=true;                                         // 0x18f4e36,0x151de62
    std::function<void(StrategicLayer&)> onHide;
    std::function<void(Change,const StrategicClump&)> onChange;
private:
    friend class StrategicScene;
    bool mActive=false,mRequested=true;                                        // 0x18f4e34,0x18f4e35
    unsigned mNext=1;                                                          // 0x18f4e38
    std::vector<StrategicClump> mClumps;                                        // 0x18f4e10

    void Hide(StrategicLayer&);
    void Notify(Change,const StrategicClump&) const;
    void Add(StrategicClump&,UserUnit&);                                       // 0xc158f0
    void Merge(StrategicClump&,const UserSelection&);                          // 0xc15910
    bool Remove(StrategicClump&,const UserUnit&);                              // 0xc15950
    void Split(const UserUnit&);
    void Highlight(StrategicClump&,bool);                                     // 0xb10ed0
    void SelectGroup(StrategicClump&,bool additive,bool gamepad);             // 0xc155c0
    void DeselectGroup(StrategicClump&,bool gamepad);                          // 0xc15770
};

class StrategicViewLuaBindings {
public:
    StrategicViewLuaBindings(LuaInitGroups&,StrategicView&);
private:
    std::vector<std::unique_ptr<CScrLuaBinder>> mForms;
};
} // namespace Moho
