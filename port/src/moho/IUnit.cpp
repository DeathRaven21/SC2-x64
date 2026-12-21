#include "IUnit.h"
#include "RWeakPtrType.h"

namespace Moho {
namespace {
struct IUnitType final : gpg::RType {
    IUnitType() { gpg::RTYPE_Register(&typeid(IUnit),this,".?AVIUnit@Moho@@"); } // 0x5e4070
    const char* GetName() const override { return "IUnit"; }                   // 0x5e40e0
    void Init() override { mSize=sizeof(IUnit); Finish(); }                     // 0x5e40d0
};
}

void IUNIT_RegisterReflection() {
    static IUnitType unit;
    static RWeakPtrType<IUnit> weak(".?AV?$WeakPtr@VIUnit@Moho@@@Moho@@");    // 0x5e4740
}
} // namespace Moho
