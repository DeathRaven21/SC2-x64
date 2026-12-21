#pragma once
#include "Task.h"

namespace Moho {
struct WeakObject {
    WeakLink* mWeakHead=nullptr;
    WeakObject()=default;
    WeakObject(const WeakObject&)=delete;
    WeakObject& operator=(const WeakObject&)=delete;
    ~WeakObject() { WEAK_InvalidateAll(mWeakHead); }
};

} // namespace Moho
