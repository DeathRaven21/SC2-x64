#pragma once
#include "ArmyResearch.h"
#include <cstddef>
#include <vector>

namespace Moho {
void InsertResearchChanges(std::vector<ResearchChanges>&,std::size_t index,
                           std::size_t count,const ResearchChanges&);
void EraseResearchChanges(std::vector<ResearchChanges>&,std::size_t first,std::size_t last);
void ResizeResearchChanges(std::vector<ResearchChanges>&,std::size_t size,
                           ResearchChanges value={});

void InsertResearchDefinitions(std::vector<STIResearchDefinitions>&,std::size_t index,
                               std::size_t count,const STIResearchDefinitions&);
void EraseResearchDefinitions(std::vector<STIResearchDefinitions>&,std::size_t first,std::size_t last);
void ResizeResearchDefinitions(std::vector<STIResearchDefinitions>&,std::size_t size,
                               STIResearchDefinitions value={});
} // namespace Moho
