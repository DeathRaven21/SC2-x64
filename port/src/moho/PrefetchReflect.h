#pragma once
#include "PrefetchSet.h"

namespace Moho {

void RegisterPrefetchReflection();

// Archive reads usually reissue requests through the process manager.
// A caller restoring into an isolated world can instead supply its host
// for the duration of a read on this thread.
class PrefetchReadScope {
    ResourceFactoryHost* previous;
public:
    explicit PrefetchReadScope(ResourceFactoryHost&);
    ~PrefetchReadScope();
    PrefetchReadScope(const PrefetchReadScope&)=delete;
    PrefetchReadScope& operator=(const PrefetchReadScope&)=delete;
};

} // namespace Moho
