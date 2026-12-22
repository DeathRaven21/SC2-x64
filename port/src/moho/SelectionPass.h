#pragma once
#include "SelectionStyle.h"
#include "UserCommand.h"
#include <list>
#include <map>

namespace Moho {
class UserOrderContext;
namespace draw {

// Graphics boundary for a selection frame. The requested texture is
// retained by the host until it is bound, replaced or the frame ends.
struct SelectionTarget {
    virtual ~SelectionTarget()=default;
    virtual void View(const Camera&)=0;
    virtual void Select(const char* technique)=0;
    virtual bool Load(const char* texture)=0;
    virtual void Bind()=0;
    virtual void Emit(const UserEntity&,float fraction,float scale)=0;
    virtual void Flush()=0;
};

struct SelectionFlash {
    ScopedWeakPtr<UserEntity> entity;                                        // +0x08
    bool visible=true;                                                       // +0x10
    float elapsed=0,phase=0,onTime=0,offTime=0,duration=0;                    // +0x14..24
};
struct SelectionPass {
    using Set=std::map<unsigned,ScopedWeakPtr<UserEntity>>;
    bool enabled=true;
    SelectionStyle style;
    UserSelection additional;                                                 // 0x18ed4a0
    Set highlighted;                                                          // player +0x4e4
    std::list<SelectionFlash> flashes;                                         // 0x152a4a0

    // During a box gesture the dragger holds the original additional set.
    // Otherwise these entries belong to this player's selection pass.
    const UserSelection& Additional(const UserOrderContext&) const;
    void AddAdditional(UserEntity*);                                          // 0xa093a0
    void ClearAdditional() { additional.clear(); }                            // 0xa093c0

    void DrawConfigured(SelectionTarget&,const Camera&,const UserOrderContext&,float fraction,
                        float seconds);
    void Draw(SelectionTarget&,const Camera&,const UserOrderContext&,float fraction,
              float seconds);                                                 // 0xa07f90
};
} // namespace draw
} // namespace Moho
