#pragma once
#include "WeakObject.h"

namespace Moho {

// The IUnit subobject carries an independent weak chain. Complete unit
// objects may have other base classes ahead of this interface.
class IUnit : public WeakObject {
public:
    IUnit()=default;                                                           // 0x795830
    virtual ~IUnit()=default;                                                  // 0x795840
    static IUnit* FromWeakHead(WeakLink** head) {
        return head ? static_cast<IUnit*>(reinterpret_cast<WeakObject*>(head)) : nullptr;
    }
};

void IUNIT_RegisterReflection();

} // namespace Moho
