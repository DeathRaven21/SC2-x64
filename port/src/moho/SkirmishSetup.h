#pragma once
#include <map>
#include <string>
#include <vector>

struct lua_State;

namespace Moho {

// The PC frontend reads skirmish data separately from the simulation's
// launch state. All strings and coordinates below survive the frontend VM.
class SkirmishSetup {
public:
    struct Start {
        std::string army;                                                       // ARMY_1, ...
        int x=0,z=0;                                                           // map coordinates
    };
    struct Map {
        std::string id,name,scenario,map,save,script;
        std::string preview,mapshot,minimap;
        int width=0,height=0,pack=0;
        std::vector<Start> starts;
    };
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
    void Load(lua_State*,const std::vector<std::string>& scenarioPaths);
    const std::vector<Map>& Maps() const { return mMaps; }
    // An offline catalog has no platform-supplied map pack grants. Keep
    // these entries separate from both Maps and FindMap.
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
    std::vector<Map> mMaps,mOther;
    std::vector<Choice> mFactions,mAI;
    std::vector<Option> mOptions;
};
} // namespace Moho
