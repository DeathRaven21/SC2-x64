#pragma once
#include <functional>
#include <map>
#include "PatchableMetadata.h"
#include <string>
#include <vector>

struct lua_State;

namespace Moho {
class SharedRandom;

// The PC frontend reads skirmish data separately from the simulation's
// launch state. All strings and coordinates below survive the frontend VM.
class SkirmishSetup {
public:
    static SkirmishSetup& Get();                                              // 0xaff250, 0xaff1c0
    struct Start {
        std::string army;                                                       // ARMY_1, ...
        int x=0,z=0;                                                           // map coordinates
    };
    struct Map {
        std::string id,name,scenario,map,save,script;
        std::string preview,mapshot,minimap;
        int width=0,height=0,pack=0;
        bool inPool[2]{};                                                      // +0x110,+0x111
        std::vector<Start> starts;
    };
    using MatchPools=PatchableMetadata::MapLists;
    struct Choice {
        std::string key,name,help;
    };
    struct Option {
        std::string key,label,help,pref;
        unsigned index=0,initial=0;                                            // one-based PC ui_index, zero-based initial
        std::vector<Choice> values;
    };
    using Settings=std::map<std::string,std::string>;
    // Use the mounted game VFS. The explicit overload accepts only the
    // supplied scenario paths and reads the same data through doscript.
    void Load();
    void Load(lua_State*);
    using MapAccess=std::function<bool(int)>;
    void LoadWithPacks(lua_State*,const MapAccess&);
    void Load(lua_State*,const std::vector<std::string>& scenarioPaths);
    void Load(lua_State*,const std::vector<std::string>& scenarioPaths,const MatchPools&);
    const Map* LastScenario(const std::string& savedId) const;                  // 0xac1a50
    bool RandomMap(unsigned pool,Map& result,SharedRandom&) const;              // 0xac1810
    const std::vector<Map>& Maps() const { return mMaps; }
    // Unknown pack types stay separate from both Maps and FindMap.
    const std::vector<Map>& OtherMaps() const { return mOther; }
    const std::vector<Choice>& Factions() const { return mFactions; }
    const std::vector<Choice>& AI() const { return mAI; }
    int AIIndex(const std::string& key) const;
    std::string AIKey(unsigned index) const;
    std::string AIName(const std::string& key) const;
    const std::vector<Option>& Options() const { return mOptions; }
    const Map* FindMap(const std::string& id) const;
    Settings Defaults() const;
private:
    void LoadSources(lua_State*,const std::vector<std::string>&,const MapAccess&);
    void LoadCatalog(lua_State*,const std::vector<std::string>&,const MatchPools&,const MapAccess&);
    std::vector<Map> mMaps,mOther;
    std::vector<Choice> mFactions,mAI;
    std::vector<Option> mOptions;
};

// The in-game controls evaluate aitypes.lua for each query. Detached
// browsers can still use the independently loaded setup catalog.
struct SkirmishAITypes {
    lua_State* lua=nullptr;
    const SkirmishSetup* catalog=nullptr;
    int Length() const;                                                       // 0xc7ae20, -1 if script fails
    std::string Key(unsigned position) const;                                  // 0xc7afc0
    std::string Name(const std::string& key) const;                            // 0xc7b300
    std::vector<std::string> Names() const;                                   // 0xc7b7b0
    int Index(const std::string& key) const;                                   // 0xc7bb50
    unsigned Count() const;                                                   // 0xc7bee0
};
} // namespace Moho
