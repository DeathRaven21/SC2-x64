#pragma once
#include "LifeBarConsole.h"

namespace Moho {
class UserUnit;
namespace draw {
struct LifeBarFont {
    virtual ~LifeBarFont()=default;
    virtual bool Acquire(int size,const char* face)=0;
    virtual float Width(const char* text)=0;
    virtual float Height() const=0;
    virtual void Text(Point2 position,const char* text,unsigned color)=0;
};

struct LifeBarLabel {
    LifeBarFont& font;
    const LifeBarSettings& settings;
    const Camera& camera;
    const UserUnit& unit;
    gpg::Vector3 position;
    bool hidden;

    Point2 CustomName(Point2 anchor) const;                                     // 0xa61560
    Point2 GroupNames(Point2 anchor) const;                                     // 0xa618f0
};
bool HasLabelPoint(Point2 p);                                                 // 0xa641f0
} // namespace draw
} // namespace Moho
