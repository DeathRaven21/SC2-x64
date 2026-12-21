#pragma once
#include "EntityCategory.h"
#include "ResearchCommand.h"
#include <map>
#include <string>
#include <utility>

namespace Moho {
class LuaObject;
class Sim;

struct ResearchDef {
    ResearchDef()=default;                                                   // 0x80adb0
    explicit ResearchDef(std::string name) : mName(std::move(name)) {}        // 0x80ad10
    unsigned mLevel=0,mFlags=0;
    std::map<unsigned,EntityCategory> mModifiers;                             // +0x08
    std::string mName;                                                        // +0x14
};
using ResearchDefinitions=std::map<unsigned,ResearchDef>;
using ResearchChanges=std::map<unsigned,SResearchSyncInfo>;

// The initial player view receives only the name and current flags.
// Levels and predicted costs are maintained separately by the user army.
struct STIResearchInfo {                                                       // 0x81d130
    std::string mName;
    unsigned mFlags=0;
};
using STIResearchDefinitions=std::map<unsigned,STIResearchInfo>;

// The script's table traversal order determines the numeric technology IDs.
LuaObject ResearchTable(Sim&);
void ReadResearchDefinitions(ResearchDefinitions&,RRuleGameRules&,const LuaObject& table);
} // namespace Moho
