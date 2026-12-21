#pragma once
#include "AiMarker.h"

namespace Moho {
// The native marker utility owns these fields. Its archive exposes both
// together as a graph manager without transferring ownership of the view.
struct SGraphManager {
    gpg::RType* GetClass() const;                                            // 0x911c80
    gpg::RRef GetDerivedObjectRef();                                         // 0x911ca0
    std::map<std::string,SGraphTree>& mTrees;
    float& mGraphDistance;
};

void GRAPH_RegisterArchive();
} // namespace Moho
