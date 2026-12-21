#pragma once
#include "UserOrder.h"

namespace Moho {
class UserWorldInput;
struct MauiEvent;
struct WorldCursor;
namespace draw { struct Frustum; }

// Captured for one gesture. Highlights are weak, just as in the view's
// committed selection, so a unit may disappear between motion and release.
class SelectionDragger2D {
public:
    SelectionDragger2D(const WorldCursor&,int key);
    bool Dragging() const { return mDragging; }                               // 0xc0fe30
    int Key() const { return mKey; }
    const UserSelection& Highlights() const { return mHighlights; }
    gpg::Rect2f Rectangle() const;
    gpg::Vector3 Origin() const { return mOrigin; }
private:
    friend class UserWorldInput;
    draw::Frustum Frustum(const UserWorldInput&) const;                       // 0xc10030
    UserSelection Candidates(const UserWorldInput&) const;                   // 0xc0faf0
    void Motion(const UserWorldInput&,const MauiEvent&);                       // 0xc0fe40
    void End(UserWorldInput&,const MauiEvent&);                               // 0xc0f470

    int mKey;
    float mStartX,mStartY;                                                     // +0x10
    gpg::Vector3 mOrigin;                                                      // +0x18
    bool mDragging=false;                                                      // +0x24
    float mX=0,mY=0;                                                          // +0x28
    UserSelection mHighlights;                                                 // 0x18ed4a0
};
} // namespace Moho
