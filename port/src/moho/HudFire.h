#pragma once
#include "UIScene.h"
#include "UserOrder.h"

namespace Moho::ui {
// Scanning a selection and issuing an order have different eligibility
// rules. The state displayed is the last one reported by the simulation.
struct HudFire {
    Scene& panel;

    struct Icon {
        int state=3;
        void Include(const UserUnit&);
        void Apply(Element&) const;
    };
    void Refresh(const UserSelection&) const;                       // 0xbcbe20
    void Set(UserOrderContext&,EFireState) const;                   // 0xbcbc80
    void Cycle(UserOrderContext*) const;                            // 0xbcba90
};
} // namespace Moho::ui
