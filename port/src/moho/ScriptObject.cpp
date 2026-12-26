#include "ScriptObject.h"
#include "LuaCallObserver.h"
#include "InstanceCounter.h"
#include "LuaFactory.h"
#include "KoreReflection.h"
#include "gpg/Str.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
using Pointer=gpg::RPointerType<CScriptObject>;
InstanceCounter counter{"class Moho::CScriptObject"};                           // 0x18f82d4

struct RestoreTop {
    lua_State* state;
    int top;
    explicit RestoreTop(lua_State* s) : state(s),top(lua_gettop(s)) {}
    ~RestoreTop() { lua_settop(state,top); }
};

LuaMetatableFactory& Factory() {                                                // 0x1577cc4
    static LuaMetatableFactory factory{LuaSaveSlot::ScriptObject};
    return factory;
}

int PushArguments(lua_State* state,std::initializer_list<const LuaObject*> values) {
    int count=0;
    for (auto* value:values) {
        if (!value->State()) break;
        if (value->State()!=state || !value->Push()) return -1;
        ++count;
    }
    return count;
}

// The LuaPlus object helpers read _c_object and __call without a metamethod.
// Ordinary instance methods use table indexing and can come from __index.
int GetMember(lua_State* state) {
    lua_gettable(state,1);
    return 1;
}

CScriptObject** Slot(lua_State* state,int index) {
    if (lua_type(state,index)!=LUA_TUSERDATA ||
        lua_objlen(state,index)!=sizeof(gpg::RType*)+sizeof(CScriptObject*)) return nullptr;
    auto** header=static_cast<gpg::RType**>(lua_touserdata(state,index));
    if (*header!=Pointer::Get()) return nullptr;
    return Pointer::FromRef({header+1,*header});
}

int Destroyed(lua_State* state) {                                                // 0x4fbdc0
    lua_pushboolean(state,!CScriptObject::Find(state,1));
    return 1;
}

struct CScriptObjectTypeInfo final : gpg::RType {
    CScriptObjectTypeInfo() {
        gpg::RTYPE_Register(&typeid(CScriptObject),this,".?AVCScriptObject@Moho@@");
    }
    void Init() override {
        mSize=sizeof(CScriptObject);
        auto* base=gpg::RTYPE_Of<gpg::RObject>();
        AddBase({base->GetName(),base,0});
        Finish();
    }
    const char* GetName() const override { return "CScriptObject"; }
};
} // namespace

struct CScriptObjectSerializer {
    static void Load(gpg::ReadArchive* a,void* p,int,gpg::RRef*) {               // 0x4fd0b0
        auto& object=*static_cast<CScriptObject*>(p);
        auto* type=gpg::RTYPE_Of<LuaObject>();
        gpg::RRef owner{};
        LuaObject holder;
        a->Read(type,&holder,&owner);
        // On reuse, leave a named holder pointing to this object intact.
        // Invalidate a displaced native slot before dropping its reference.
        if (auto* state=object.mHolder.State()) {
            RestoreTop restore(state);
            if (state!=holder.State() || !object.mHolder.Push() || !holder.Push() ||
                !lua_rawequal(state,-1,-2)) object.Detach();
        }
        object.mHolder=holder;
        owner={};
        a->Read(type,&object.mTable,&owner);
    }

    static void Save(gpg::WriteArchive* a,void* p,int,gpg::RRef*) {              // 0x4fd130
        auto& object=*static_cast<CScriptObject*>(p);
        auto* type=gpg::RTYPE_Of<LuaObject>();
        gpg::RRef owner{};
        a->Write(type,&object.mHolder,&owner);
        owner={};
        a->Write(type,&object.mTable,&owner);
    }
};

void CScriptObject::RegisterReflection() {
    static CScriptObjectTypeInfo info;
    static gpg::SerSaveLoadHelper<CScriptObject> serializer(                    // 0x4fbfc0
        CScriptObjectSerializer::Load,CScriptObjectSerializer::Save);
    static const bool initialized=[] { Kore::RegisterReflection(); return true; }();
    (void)initialized;
}

const LuaBinding CScriptObject::IsDestroyed{                                    // 0x4fbd60
    "IsDestroyed","Has the c++ object been destroyed?",Destroyed
};

void CScriptObject::Register(lua_State* state) {
    RegisterReflection();
    Factory();
    RegisterLuaBindings(state,&IsDestroyed,1,nullptr);
}

int CScriptObject::InstanceCount() { return counter.Update(0); }

CScriptObject::CScriptObject() { counter.Update(1); }

CScriptObject::CScriptObject(const LuaObject& prototype,const LuaObject& a,
                             const LuaObject& b,const LuaObject& c) : CScriptObject() {
    Initialize(prototype,a,b,c);
}

CScriptObject::~CScriptObject() {
    Detach();
    counter.Update(-1);
}

std::string CScriptObject::Describe() const {
    auto address=static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(this));
    return gpg::STR_Printf("CScriptObject at %08llx",address);
}

bool CScriptObject::Initialize(const LuaObject& prototype,const LuaObject& a,
                               const LuaObject& b,const LuaObject& c) {
    auto* state=prototype.State();
    if (!state) return false;
    LuaObject table;
    {
        RestoreTop restore(state);
        if (!prototype.Push()) return false;
        const bool tablePrototype=lua_istable(state,-1);
        if (lua_getmetatable(state,-1)) {
            lua_pushliteral(state,"__call");
            lua_rawget(state,-2);
        } else lua_pushnil(state);
        if (lua_isnil(state,-1)) {
            lua_newtable(state);
            // 0xed6930 only uses a table-valued prototype as a metatable.
            // LuaPlus still constructs an instance for a bound scalar or nil.
            if (tablePrototype) {
                prototype.Push();
                lua_setmetatable(state,-2);
            }
        } else {
            prototype.Push();
            int count=PushArguments(state,{&a,&b,&c});
            if (count<0 || LuaCallback(state,1+count,1,"Initialize")) return false;
        }
        table=LuaObject(state,-1);
    }
    return Attach(table);
}

bool CScriptObject::Attach(const LuaObject& table) {
    auto* state=table.State();
    if (!state) return false;
    {
        RestoreTop restore(state);
        if (!table.Push() || !lua_istable(state,-1)) return false;
    }
    RegisterReflection();
    // Preserve the first LuaRefMetatable registry miss below this scope.
    auto metatable=Factory().Get(state);
    RestoreTop restore(state);
    CScriptObject* self=this;
    auto storage=LuaPushCopy(state,Pointer::MakeRef(&self));
    metatable.Push();
    lua_setmetatable(state,-2);
    LuaObject holder(state,-1);
    LuaObject instance(table);
    Detach();
    mTable=instance;
    mHolder=holder;
    // Light userdata is only accepted while this VM owns the full holder.
    lua_pushlightuserdata(state,storage.type);
    lua_pushvalue(state,-2);
    lua_rawset(state,LUA_REGISTRYINDEX);
    mTable.Push();
    lua_pushliteral(state,"_c_object");
    mHolder.Push();
    lua_rawset(state,-3);
    return true;
}

void CScriptObject::Detach() {
    if (auto* state=mHolder.State()) {
        RestoreTop restore(state);
        if (mHolder.Push() && lua_type(state,-1)==LUA_TUSERDATA) {
            if (auto** slot=Slot(state,-1)) *slot=nullptr;
            lua_pushlightuserdata(state,lua_touserdata(state,-1));
            lua_pushnil(state);
            lua_rawset(state,LUA_REGISTRYINDEX);
        }
    }
    mTable.Release();
    mHolder.Release();
}

CScriptObject* CScriptObject::Find(lua_State* state,int index) {
    return Find(state,index,nullptr);
}

CScriptObject* CScriptObject::Find(lua_State* state,int index,bool* hasHolder) {
    if (hasHolder) *hasHolder=false;
    if (!LuaArgument(state,index).IsPresent()) return nullptr;
    RestoreTop restore(state);
    lua_pushvalue(state,index);
    if (lua_istable(state,-1)) {
        lua_pushliteral(state,"_c_object");
        lua_rawget(state,-2);
    }
    if (lua_islightuserdata(state,-1)) {
        auto* key=lua_touserdata(state,-1);
        lua_rawget(state,LUA_REGISTRYINDEX);
        if (lua_touserdata(state,-1)!=key) return nullptr;
    }
    auto** slot=Slot(state,-1);
    if (hasHolder) *hasHolder=slot!=nullptr;
    return slot ? *slot : nullptr;
}

LuaObject CScriptObject::Get(const char* name) const {
    auto* state=mTable.State();
    if (!name || !state) return {};
    RestoreTop restore(state);
    lua_pushcfunction(state,GetMember);
    mTable.Push();
    lua_pushstring(state,name);
    if (LuaCallback(state,2,1,name)) return {};
    return LuaObject(state,-1);
}

bool CScriptObject::Call(const char* method,std::vector<LuaObject>& results,
                         const LuaObject& a,const LuaObject& b,const LuaObject& c,
                         const LuaObject& d,const LuaObject& e) {
    auto* state=mTable.State();
    if (!state || !method) return false;
    RestoreTop restore(state);
    struct Guard : WeakLink {
        ~Guard() { UnlinkFromChain(); }
    } guard;
    guard.Set(&mWeakHead);
    // Keep self on the stack as in 0x4fb630, even if the method drops the
    // native object. Only the local weak link is accessed after dispatch.
    mTable.Push();
    lua_pushcfunction(state,GetMember);
    lua_pushvalue(state,-2);
    lua_pushstring(state,method);
    if (LuaCallback(state,2,1,method) || !guard.mOwner || lua_isnil(state,-1)) return false;
    lua_pushvalue(state,restore.top+1);
    int count=PushArguments(state,{&a,&b,&c,&d,&e});
    if (count<0) return false;
    if (LuaCallback(state,1+count,LUA_MULTRET,method)) return false;
    const int last=lua_gettop(state);
    results.clear();
    results.reserve(last-restore.top-1);
    for (int i=restore.top+2;i<=last;++i) results.emplace_back(state,i);
    return true;
}
} // namespace Moho
