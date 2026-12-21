#pragma once
#include "LifeBarLabels.h"
#include <vector>

namespace Moho {
class UserFrameReceiver;
class UserOrderContext;
class UserUnit;
namespace draw {

struct LifeBarTarget {
    virtual ~LifeBarTarget()=default;
    virtual PrimitiveBatch& Queue()=0;
    virtual void Select(const char*)=0;
    virtual void White()=0;
    virtual LifeBarFont& Font()=0;
};

struct LifeBarView {
    const Camera& camera;
    gpg::Vector3 focus;
    unsigned army;                                                             // +0x4c4
    float fraction;
    bool showAttached=false;                                                    // show_attached_unit_lifebars
    bool suppressLabels=false;
};

// Visible units come from the camera, in the same order as the scene traversal.
// The two font passes after each unit are a separate consumer of its anchor.
unsigned DrawLifeBars(LifeBarTarget&,UserFrameReceiver&,const UserOrderContext&,
                      const LifeBarView&,const std::vector<UserEntity*>& visible,
                      const LifeBarSettings& settings=defaultLifeBars);
} // namespace draw
} // namespace Moho
