#pragma once
#include "LuaObject.h"
#include <map>
#include <string>
#include <vector>

namespace Moho {
class UserArmy;
class RUnitBlueprint;
class UserOrderContext;
struct UserResearchState;

// The PC tree is a client view. The active army owns IDs, queued costs and
// completed levels. The shipped data scripts provide the static descriptions.
class ResearchPanel {
public:
    enum class State { Researched,Available,Unavailable,Locked,Disabled };
    struct GridData {
        int unitWidth=0,unitHeight=0,elementWidth=0,elementHeight=0,iconWidth=0,iconHeight=0;
        int levelX=0,levelY=0,lineHeight=0;
        std::string levelFont,lineActive,lineInactive;
        std::map<std::string,std::string> images,colors,initial,sounds;
    };
    struct Node {
        unsigned id=0,level=0,completed=0,flags=0;
        int cost=0,column=0,row=0;
        std::string tech,label,info,affects,type,icon;
        std::vector<std::string> prerequisites;
        State state=State::Disabled;
        bool canBuy=false;
        const char* ImageKey(bool down=false) const;
        int Left(const GridData&,int origin=0) const;
        int Top(const GridData&,int origin=0) const;
    };

    // Bind inside the player's Lua state. Call Load after doscript is installed.
    ResearchPanel(lua_State*,UserOrderContext&);
    void Load();
    void Load(const LuaObject& definitions,const LuaObject& layout,const LuaObject& grid);
    static LuaObject ReadScript(lua_State*,const char* path,const char* field);
    void LoadLayout(const LuaObject& definitions,const LuaObject& layout,GridData,
                    const std::string& localizedIcon);
    static GridData ReadGrid(const LuaObject& grid,bool controller);           // 0xbf9ca0
    const GridData& Grid() const { return mGrid; }
    void Refresh();                                                           // 0xbfaa30
    int Available() const { return mBalance; }
    unsigned Id(const std::string&) const;                                     // 0xaa3910
    int Cost(unsigned id) const;                                               // 0xc00550
    // Activation energy is distinct from the research point price. A missing
    // amount hides g_usage_cost, while zero is displayed on the PC tooltip.
    int UsageCost(const std::string& tech) const;                               // -1 when absent
    std::string UnlockCategory(const std::string& tech) const;                 // ID or category
    const RUnitBlueprint* UnlockUnit(const std::string& tech) const;
    bool Unlocked(unsigned id) const;                                          // 0xc00a90
    std::vector<Node> Nodes(const std::string& group) const;
    bool HasLevels(const std::string& tech) const {
        auto it=mDefinitions.find(tech);
        return it!=mDefinitions.end() && it->second.hasBoosts;
    }
    bool TryResearch(unsigned id);                                             // 0xc00e90
    bool TryResearch(const std::string& tech);

private:
    struct Definition {
        std::string label,info,affects,type,unlockCategory;
        std::vector<std::string> prerequisites;
        int cost=0,usageCost=-1;
        bool hasBoosts=false;
        std::map<unsigned,int> boosts;
    };
    UserArmy* Focus() const;
    const Definition* Lookup(const UserResearchState*) const;
    bool CanBuy(const UserResearchState&,const Definition&) const;
    lua_State* mState;
    UserOrderContext& mOrders;
    const UserArmy* mFocus=nullptr;
    int mBalance=0;
    GridData mGrid;
    std::map<std::string,Definition> mDefinitions;
    std::map<std::string,std::vector<Node>> mGroups;
};
} // namespace Moho
