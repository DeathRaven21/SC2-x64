#pragma once
#include "ConstructionBar.h"
#include <functional>

namespace Moho { struct ID3DDeviceResources; }
namespace Moho::ui { class SceneTextures; }

namespace Moho::ui::construction {
// The player chooses the slot or queue entry in the currently visible scene.
// A button press is rechecked against the current selection at release time.
enum class Result { Ignored,Changed,Placement };
struct Press {
    bool right=false,shift=false,control=false;
    int Quantity() const { return shift?5:control?25:1; }
};
struct BuildFeedback {
    Scene* scene=nullptr;
    ID3DDeviceResources* device=nullptr;
    SceneTextures* textures=nullptr;
    std::function<void()> hideTip;
    std::function<void(const char*)> sound;
    std::function<void(Element&)> refresh;
};
void SetQueueFlag(UserOrderContext&,UserUnit&,ConstructionBar::Kind,bool enabled);
Result Activate(ConstructionBar&,const ConstructionBar::Action&,UserOrderContext&,Press);
Result Activate(ConstructionBar&,const ConstructionBar::Action&,UserOrderContext&,Press,const BuildFeedback&);
} // namespace Moho::ui::construction
