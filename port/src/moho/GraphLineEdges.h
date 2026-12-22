#pragma once
#include "SimVectorCount.h"
#include <vector>

namespace Moho {
struct CommandEdge;

// 0xa2c910. Lines are grouped by texture. Edges are owned by the command
// graph, so moving the vector never transfers ownership of an edge.
inline auto InsertLineEdge(std::vector<CommandEdge*>& lines,std::size_t at,CommandEdge* value) {
    if (lines.size()==lines.capacity())
        lines.reserve(SimVectorAppendCapacity<4>(lines.size()));
    return lines.insert(lines.begin()+at,value);
}

inline void AppendLineEdge(std::vector<CommandEdge*>& lines,CommandEdge* value) { // 0xa2a410
    if (lines.size()<lines.capacity()) lines.push_back(value);
    else InsertLineEdge(lines,lines.size(),value);
}
} // namespace Moho