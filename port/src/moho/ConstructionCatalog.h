#pragma once
#include "UserCommand.h"
#include <array>
#include <vector>

namespace Moho {
class RRuleGameRules;
class RUnitBlueprint;
class UserOrderContext;
class UserUnit;
class UserEntity;

namespace ui {
enum class ConstructionTab : unsigned {
    None=0, Units=1, Basic=2, Advanced=3, Experimental=4, Upgrades=5, Storage=6
};
using ConstructionTabs=std::array<ConstructionTab,3>;

namespace construction {
using Choices=std::vector<RUnitBlueprint*>;
bool Category(const RUnitBlueprint&,const char*);                              // 0xbdade0
bool Accepts(ConstructionTab,const RUnitBlueprint&);                            // 0xbd4340
bool Before(const RUnitBlueprint*,const RUnitBlueprint*);                      // 0xbd29c0
void Sort(Choices&);                                                           // 0xbde750
bool Eligible(const UserUnit&,const RRuleGameRules*,unsigned focusArmy);       // 0xbd9490
bool Eligible(const UserUnit&,const RRuleGameRules*,unsigned focusArmy,bool controller);
bool InFocusArmy(const UserEntity&,const UserOrderContext&);
bool Eligible(const UserUnit&,const UserOrderContext&,bool controller);
std::vector<UserUnit*> Builders(UserOrderContext&,bool controller);
std::vector<UserUnit*> Builders(UserOrderContext&);                           // 0xbd13f0
std::vector<UserUnit*> Builders(UserOrderContext&,const UserSelection&,bool controller); // 0xbd1330
Choices Options(UserOrderContext&,UserUnit*);                                  // 0xbd68f0
ConstructionTabs Tabs(const UserUnit&,const RRuleGameRules*);
const char* Label(ConstructionTab);
} // namespace construction
} // namespace ui
} // namespace Moho
