#include "AiPersonality.h"
#include "InstanceCounter.h"
#include "LuaFactory.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "Sim.h"
#include "gpg/Log.h"
#include <cstring>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
InstanceCounter counter{"class Moho::CAiPersonality"};

template<class T> struct TypeInfo final : gpg::RType {
    const char* name;
    TypeInfo(const char* n,const char* descriptor) : name(n) {
        gpg::RTYPE_Register(&typeid(T),this,descriptor);
    }
    void Init() override {
        mSize=sizeof(T);
        if constexpr (std::is_same_v<T,CAiPersonality>) {
            auto* base=gpg::RTYPE_Of<CScriptObject>();
            AddBase({base->GetName(),base,0});
        }
        Finish();
    }
    const char* GetName() const override { return name; }
};

LuaObject ImportField(Sim& sim,const char* key) {
    auto* state=sim.mLua;
    if (!state) throw LuaRuntimeError("AI personality requires a simulation script state");
    auto imported=LuaImport(state,"/lua/ai/aipersonality.lua");
    if (!imported.Push()) return {};
    LuaObject module(state,-1);
    lua_pop(state,1);
    return LuaRawField(module,key);
}

LuaObject Prototype(Sim& sim) {                                                // 0x673340
    auto prototype=ImportField(sim,"AIPersonality");
    if (LuaIsNil(prototype)) {
        gpg::LOG_Printf("Can't find AIPersonality, using CAiPersonality directly");
        return AiPersonalityMethods().Get(sim.mLua);
    }
    return prototype;
}

std::string Text(lua_State* L,int index) {
    lua_rawgeti(L,-1,index);
    const char* text=lua_tostring(L,-1);
    if (!text) throw LuaRuntimeError("invalid AI personality string");
    std::string result=text;
    lua_pop(L,1);
    return result;
}

template<std::size_t N>
void Pairs(lua_State* L,int index,std::array<SValuePair,N>& out) {
    for (auto& pair:out) {
        lua_rawgeti(L,-1,index++);
        if (!lua_istable(L,-1)) throw LuaRuntimeError("invalid AI personality pair");
        lua_rawgeti(L,-1,2);
        lua_rawgeti(L,-2,1);
        pair.second=float(lua_tonumber(L,-2));
        pair.first=float(lua_tonumber(L,-1));
        lua_pop(L,3);
    }
}

void Strings(lua_State* L,int index,std::vector<std::string>& out,const std::vector<std::string>* source=nullptr) {
    out.clear();
    lua_rawgeti(L,-1,index);
    if (lua_istable(L,-1)) {
        const auto length=LuaLength(L,-1);
        for (unsigned n=1;n<=length;++n) {
            if (source && n>source->size()) throw LuaRuntimeError("invalid AI personality favourite list");
            out.push_back(source ? (*source)[n-1]:Text(L,int(n)));
        }
    }
    lua_pop(L,1);
}
} // namespace

LuaMetatableFactory& AiPersonalityMethods() {
    static LuaMetatableFactory factory{LuaSaveSlot::Personality};
    return factory;
}

void CAiPersonality::RegisterReflection() {
    CScriptObject::RegisterReflection();
    static TypeInfo<SValuePair> pair("SValuePair",".?AUSValuePair@Moho@@");
    static TypeInfo<CAiPersonality> type("CAiPersonality",".?AVCAiPersonality@Moho@@");
}
gpg::RType* CAiPersonality::GetClass() const { return gpg::RTYPE_Of<CAiPersonality>(); }
gpg::RRef CAiPersonality::GetDerivedObjectRef() { return {this,GetClass()}; }
CAiPersonality::CAiPersonality() { counter.Update(1); }
CAiPersonality::CAiPersonality(Sim& sim) : CScriptObject(Prototype(sim)),mSim(&sim),
    mPersonalityName("None"),mChatPersonality("None"),mWeight(0.5f) {
    counter.Update(1);
}
CAiPersonality::~CAiPersonality() { counter.Update(-1); }
int CAiPersonality::InstanceCount() { return counter.Update(0); }

void CAiPersonality::LoadTemplate() {
    if (!mSim) throw LuaRuntimeError("AI personality has no simulation");
    auto table=ImportField(*mSim,"AIPersonalityTemplate");
    if (!table.State() || LuaIsNil(table)) {
        gpg::LOG_Printf("Can't find AIPersonalityTemplate");
        return;
    }
    auto* L=table.State();
    struct Restore {
        lua_State* L;
        int top;
        ~Restore() { lua_settop(L,top); }
    } restore{L,lua_gettop(L)};
    if (!table.Push() || !lua_istable(L,-1)) throw LuaRuntimeError("invalid AI personality templates");
    const auto count=LuaLength(L,-1)&0xffff;
    for (unsigned i=1;i<=count;++i) {
        lua_rawgeti(L,-1,int(i));
        if (lua_istable(L,-1) && LuaLength(L,-1)==33 && !_stricmp(Text(L,1).c_str(),"AverageJoe")) {
            mPersonalityName=Text(L,1);
            mChatPersonality=Text(L,2);
            Pairs(L,3,mPreferences);
            Strings(L,18,mFavouriteStructures);
            Pairs(L,19,mUnitEmphasis);
            // 0x6752d2 counts slot 27 but indexes the retained slot 18 table.
            Strings(L,27,mFavouriteUnits,&mFavouriteStructures);
            Pairs(L,28,mBehaviour);
            return;
        }
        lua_pop(L,1);
    }
    gpg::LOG_Printf("Can't find the template for personality ");
}
} // namespace Moho
