#pragma once
#include "Blueprint.h"
#include <vector>

namespace Moho {

struct RSquadMakeup {
    std::string mCategory;
    int mUnitMin=-1,mUnitMax=-1;                                                // 0x575aa0
    std::string mSquad,mFormationName;
};

class RPlatoonBlueprint : public RBlueprint {
public:
    RPlatoonBlueprint(const std::string& name,ISpec* spec) : RBlueprint(name,spec) {} // 0x575cf0
    gpg::RType* GetClass() const override;                                      // 0x575a60
    gpg::RRef GetDerivedObjectRef() override;                                    // 0x575a80
    void PostLoad() override {}                                                  // 0x575d80
    std::vector<RSquadMakeup> mGlobalSquads;
};

void PLATOON_RegisterReflection();

} // namespace Moho
