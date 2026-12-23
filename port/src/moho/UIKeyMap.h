#pragma once
#include "Console.h"
#include "LuaBinder.h"
#include <array>

namespace Moho {
class CommandLine;
class LuaObject;
struct MauiKeyEvent;

class UIKeyMap {
public:
    explicit UIKeyMap(Console&);
    static UIKeyMap& Get();

    bool Initialize(lua_State*);                                              // 0xa36b50
    void Load(lua_State*);                                                    // 0xa373e0
    void Add(const LuaObject&);                                               // 0xa36eb0
    void Remove(const LuaObject&);                                            // 0xa37100
    void Clear();                                                             // 0xa37240
    void SetName(unsigned,const std::string&);                                 // 0xa36d20
    std::string Name(unsigned) const;                                         // 0xa36d50
    unsigned Find(const std::string&) const;                                  // 0xa36e60
    std::string Format(unsigned) const;                                       // 0xa376b0
    unsigned Parse(const std::string&) const;                                 // 0xa37790

    // Windows supplies the repeat bit in the high word of the raw flags.
    // The host owns its options and handles the unbound Return action.
    const CommandLine* options=nullptr;
    std::function<void(bool shift,bool control,bool alt)> onReturn;
    // Read the current assignment without dispatching another action.
    bool HasAction(const MauiKeyEvent&) const;
    bool MatchesAction(const MauiKeyEvent&,const char* action) const;
    void HandleKey(MauiKeyEvent&,unsigned rawFlags);                          // 0xa36bf0, 0xa36d10

    static const LuaBinding bindings[3];
    void Register(lua_State*);
private:
    void SetNames(const LuaObject&);                                          // 0xa372b0
    void BindKey(const ConsoleArgs&);                                         // 0xa37d30
    void SetKeyName(const ConsoleArgs&);                                      // 0xa37eb0
    void DumpBindings() const;                                                // 0xa37c00
    void DumpNames() const;                                                   // 0xa37cf0

    Console& mConsole;
    std::array<std::string,256> mNames;                                       // 0x18ed658
    std::map<unsigned,std::string> mActions;                                  // 0x18ef258
    std::map<unsigned,bool> mRepeat;                                          // 0x18ef264
    CConFunc mBind,mDumpBindings,mSetName,mDumpNames;
};

struct UIKeyMapBindings {
    UIKeyMapBindings(LuaInitGroups&,UIKeyMap&);
private:
    CScrLuaBinder mAdd,mRemove,mClear;
};

} // namespace Moho
