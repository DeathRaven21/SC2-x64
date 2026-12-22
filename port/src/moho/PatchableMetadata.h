#pragma once
#include <set>
#include <string>

struct lua_State;
namespace Moho {
class LuaObject;

// The player imports a single snapshot of the map pools and matching brackets.
// All names remain owned here after the Lua references have been released.
class PatchableMetadata {
public:
    static constexpr auto Path="/lua/common/patchable_metadata.lua";
    struct MapNameLess {
        bool operator()(const std::string&,const std::string&) const;
    };
    using MapSet=std::set<std::string,MapNameLess>;
    struct MapLists {
        MapSet ids[2];                                                        // +0x04, +0x10
    };
    struct Bracket {
        unsigned minimum=0,maximum=0;
        std::string name;
        unsigned char flag=0;
        bool operator<(const Bracket& other) const { return minimum<other.minimum; }
    };
    using Brackets=std::set<Bracket>;
    static const PatchableMetadata& Get();                                    // 0xabe930
    explicit PatchableMetadata(lua_State*);                                    // 0xabeaf0
    explicit PatchableMetadata(const LuaObject&);
    virtual ~PatchableMetadata()=default;                                     // 0xabe9a0, 0xabea70

    bool Ranked(const std::string& id) const { return maps.ids[0].count(id)!=0; }
    bool Unranked(const std::string& id) const { return maps.ids[1].count(id)!=0; }
    bool FindBracket(float rating,Bracket& result) const;                       // 0xabf2b0
    MapLists maps;
    Brackets brackets;                                                        // +0x1c
};
} // namespace Moho
