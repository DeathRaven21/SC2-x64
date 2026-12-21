#pragma once
#include "STICollections.h"
#include "UserWorldView.h"

namespace Moho::ui::construction {
struct CargoGroup {
    RUnitBlueprint* blueprint=nullptr;
    unsigned count=0;
    UserSelection passengers;
    bool Marked(const WorldOrderServices&) const;
};

const char* Domain(const RUnitBlueprint&);
std::vector<CargoGroup> Cargo(const UserOrderContext&,const STIAttachments&,unsigned offset);
bool ToggleCargo(UserOrderContext&,WorldOrderServices&,const UserUnit&,const CargoGroup&);
} // namespace Moho::ui::construction
