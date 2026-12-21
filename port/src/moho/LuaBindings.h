#pragma once

struct lua_State;

namespace Moho {

// Global CScrLuaBinder entries. Help stays available to the console.
struct LuaBinding {
    const char* name;
    const char* help;
    int (*callback)(lua_State*);
    const char* Help() const { return help; } // 0x41b120
};

// The context is borrowed and must outlive any bound function. Registration
// leaves the stack unchanged and stores the context as closure upvalue 1.
void RegisterLuaBindings(lua_State*,const LuaBinding*,unsigned count,void* context);
void* LuaBindingContext(lua_State*);

unsigned LuaLength(lua_State*,int index);                                      // 0x5d6450

class LuaArgument {
public:
    LuaArgument(lua_State* state,int index) : mState(state),mIndex(index) {}
    lua_State* State() const { return mState; }
    unsigned Length() const { return LuaLength(mState,mIndex); }               // 0x5d64d0
    LuaArgument RawGetI(int key) const;                                       // 0x5d6400
    bool IsPresent() const;
    bool IsNil() const;
    int Type() const;                          // 0x500ab0, -1 for an absent slot
    bool IsBoolean() const;                                                 // 0x7d9fb0
    bool IsNumber() const;                     // 0x500b30, excludes numeric strings
    lua_State* Thread() const;                 // 0x5008a0
    bool ToBoolean() const;
    float ToNumber() const;
    int ToInteger() const;
    const char* ToString() const; // numbers become strings in the stack slot
private:
    lua_State* mState;
    int mIndex;
};

class LuaReference;

// The original guard's destructor is a no-op. It records the initial
// stack height without popping the function's return values.
class LuaStack {
public:
    explicit LuaStack(lua_State*);
    int InitialTop() const { return mInitialTop; }
    int Top() const;
    bool SetTop(int);
    bool Insert(int index);                                                   // 0x50d8d0
    LuaArgument TopArgument() const { return (*this)[Top()]; }
    LuaArgument PushBoolean(bool value);
    LuaArgument PushReference(const LuaReference&);
    LuaArgument operator[](int index) const { return {mState,index}; }
private:
    lua_State* mState;
    int mInitialTop;
};

// An owning LuaPlus object reference uses the Lua registry on the port.
// Destroy or release the reference before closing the state.
class LuaReference {
public:
    explicit LuaReference(lua_State*,int index);
    LuaReference(const LuaReference&)=delete;
    LuaReference& operator=(const LuaReference&)=delete;
    ~LuaReference() { Release(); }
    void Release();
    bool Push() const;
    lua_State* State() const { return mState; }
private:
    lua_State* mState = nullptr;
    int mReference = 0;
};

} // namespace Moho
