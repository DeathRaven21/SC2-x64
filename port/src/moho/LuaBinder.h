#pragma once
#include "LuaFactory.h"

namespace Moho {

class CScrLuaInitForm;

class LuaInitGroup {
public:
    LuaInitGroup(LuaInitGroup*& head,const char* name);                        // 0x500e50
    LuaInitGroup(const LuaInitGroup&)=delete;
    LuaInitGroup& operator=(const LuaInitGroup&)=delete;
    void Apply(lua_State*);                                                    // 0x500e80
    const char* Name() const { return mName; }
    bool Initialized() const { return mInitialized; }
    const CScrLuaInitForm* First() const { return mFirst; }
    const LuaInitGroup* Next() const { return mNext; }
private:
    friend class CScrLuaInitForm;
    const char* mName;
    CScrLuaInitForm* mFirst=nullptr;
    bool mInitialized=false;
    LuaInitGroup* mNext;
};

// Initialization order is reversed by prepending each entry. The initialized
// flag records that a list was run but does not suppress later runs.
class LuaInitGroups {
    LuaInitGroup* mHead=nullptr;
public:
    LuaInitGroup core{mHead,"Core"};                                           // 0x1066540
    LuaInitGroup user{mHead,"User"};                                           // 0x1066560
    LuaInitGroup unsafe{mHead,"Unsafe"};                                       // 0x10668e0
    LuaInitGroup sim{mHead,"Sim"};                                             // 0x107fdf0
    const LuaInitGroup* Head() const { return mHead; }                         // 0x50e1f0
};

// Construct groups first. Names, help, factories and closure contexts are
// borrowed. The caller owns each form and can unlink it by destroying it.
class CScrLuaInitForm {                                                        // 0x13496f4
public:
    CScrLuaInitForm(LuaInitGroup&,const char* name,const char* category,const char* help);
    virtual void Apply(lua_State*) const=0;
    virtual ~CScrLuaInitForm();
    CScrLuaInitForm(const CScrLuaInitForm&)=delete;
    CScrLuaInitForm& operator=(const CScrLuaInitForm&)=delete;
    const char* Name() const { return mName; }
    const char* Category() const { return mCategory; }
    const char* Help() const { return mHelp; }
    const CScrLuaInitForm* Next() const { return mNext; }
private:
    friend class LuaInitGroup;
    const char *mName,*mCategory,*mHelp;
    CScrLuaInitForm* mNext;
    LuaInitGroup& mGroup;
};

class CScrLuaBinder : public CScrLuaInitForm {                                 // 0x133b3ac
public:
    CScrLuaBinder(LuaInitGroup&,const LuaBinding&,const char* category="<global>",
                  const LuaFactory* target=nullptr,void* context=nullptr);       // 0x41b130
    void Apply(lua_State*) const override;                                     // 0x501450
private:
    int (*mCallback)(lua_State*);
    const LuaFactory* mTarget;
    void* mContext;
};

class CScrLuaClassBinder : public CScrLuaInitForm {                            // 0x13462f4
public:
    CScrLuaClassBinder(LuaInitGroup&,const char* path,const LuaFactory&,const char* category);
    void Apply(lua_State*) const override;                                     // 0x501590
private:
    const LuaFactory& mFactory;
};

class CScrLuaBaseClassSpec : public CScrLuaInitForm {                          // 0x1362e6c
public:
    CScrLuaBaseClassSpec(LuaInitGroup&,const LuaFactory& derived,const LuaFactory& base,
                         const char* category,const char* help);
    void Apply(lua_State*) const override;                                     // 0x5017a0
private:
    const LuaFactory &mDerived,&mBase;
};

// The entire source string is also used as the chunk name.
bool TryLuaChunk(lua_State*,const char* source);                               // 0x501e00

} // namespace Moho
