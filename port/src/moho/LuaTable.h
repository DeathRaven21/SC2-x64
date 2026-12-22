#pragma once
#include "LuaObject.h"

namespace Moho {

bool LuaIsNil(const LuaObject&);                                              // 0x46f260
bool LuaIsTable(const LuaObject&);
LuaObject LuaNil(lua_State*);                                                 // 0x46f3c0
LuaObject LuaRawField(const LuaObject&,const char* name);                       // 0x46f3a0

LuaObject LuaRawField(const LuaObject&,const LuaObject& key);                   // 0xecbe50
void LuaRawAssign(const LuaObject&,const LuaObject& key,const LuaObject& value); // 0xeccfe0

// LuaPlus keeps all three values alive independently and restores the
// stack after each step. The last valid pair remains after reaching end.
class LuaTableIterator {
public:
    explicit LuaTableIterator(const LuaObject& table);                         // 0x46f6b0
    explicit operator bool() const { return mValid; }                          // 0x46f2c0
    const LuaObject& Key() const { return mKey; }
    const LuaObject& Value() const { return mValue; }
    void Reset();                                                             // 0x46f690
    LuaTableIterator& operator++();                                            // 0x46f2d0, 0x46f4d0
private:
    LuaObject mTable,mKey,mValue;
    bool mValid=false;
};

} // namespace Moho
