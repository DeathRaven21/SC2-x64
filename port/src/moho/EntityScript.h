#pragma once

namespace gpg { struct Vector3; }
namespace Moho {
class Entity;
class LuaObject;
class CScriptObject;
float GetShieldHealth(Entity&);                                             // 0x691e10
bool TestEntityMethod(CScriptObject&,const char* method);                    // 0x691c00
bool TestEntityMethod(Entity&,const char* method,Entity* argument=nullptr); // 0x691c00, 0x78e550
// Call a method with the entity table as self. Nil and false disable it.
// The original outer handlers catch runtime_error and resume cleanup.
void CallEntityMethod(CScriptObject&,const char* method);                    // 0x6381f0
void CallEntityMethod(CScriptObject&,const char* method,bool value);          // 0x6e6b40
void CallEntityMethod(CScriptObject&,const char* method,const char* value);   // 0x70a350, 0x6c7700
void CallEntityMethod(CScriptObject&,const char* method,const char* bone,
                      const gpg::Vector3& position);                          // 0x70fa60
void CallEntityMethod(CScriptObject&,const char* method,const char* text,
                      int level,int modifier);                                 // 0x817b40
void CallEntityMethod(CScriptObject&,const char* method,
                      const char* text,const char* state);                     // 0x64f350
void CallEntityMethod(Entity&,const char* method,const char*,const LuaObject&); // 0x6abb30
void CallEntityMethod(CScriptObject&,const char* method,const LuaObject&);   // 0x637fa0
void CallEntityMethod(CScriptObject&,const char* method,const LuaObject&,float); // 0x8f3330
void CallEntityMethod(Entity&,const char* method,const LuaObject&);          // 0x637fa0
void CallEntityMethod(CScriptObject&,const char* method,Entity* other);      // 0x6ac1a0
void CallEntityMethod(Entity&,const char* method,Entity* other);              // 0x69ce40
void CallEntityMethod(Entity&,const char* method,float value,float previous); // 0x766700
void CallEntityMethod(Entity&,const char* method);                            // 0x6381f0
void CallEntityMethod(Entity&,const char* method,
                      const char* value,const char* previous);                // 0x766990
void CallEntityMethod(CScriptObject&,const char* method,const char* name,
                      const char* bone,int value);                            // 0x7a69e0
void CallEntityIntegerMethod(CScriptObject&,const char* method,int value);   // 0x72bb30
} // namespace Moho
