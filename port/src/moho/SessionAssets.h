#pragma once
#include "PrefetchSet.h"

namespace Moho {
class Sim;
struct SimSessionOptions;

// Both prefetch passes append to the same pending list at Sim +0x8e0.
// The additional mesh handles at +0xb5c keep secondary meshes resident.
class SessionAssets {
public:
    void Preload(Sim&,const SimSessionOptions&);
    bool IsReady() const;                                                     // 0x876cc0
private:
    CPrefetchSet mPending;
    std::vector<std::shared_ptr<void>> mMeshes;
};
} // namespace Moho
