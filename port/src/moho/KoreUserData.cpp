#include "KoreArchiveInternal.h"
#include "KoreLuaInternal.h"
#include "LuaFactory.h"
#include <algorithm>

namespace Moho::Kore::detail {
namespace {
void SaveData(WriteArchive* a,void* p,int,RRef*,SerSaveConstructResult* out) {   // 0x4e0140
    const auto& data=*static_cast<UserData*>(p);
    if (!data.object.mType || !data.object.mObj) throw LuaRuntimeError("invalid userdata");
    // Script object holders store a reflected pointer slot. The binary
    // archive handles that slot through RIndexed even without a serializer.
    // Script-facing text archives keep their existing payload restrictions.
    if (!data.object.mType->mSerSave &&
        (!data.object.mType->IsPointer() || !dynamic_cast<BinaryWriteArchive*>(a)))
        throw LuaRuntimeError("unsupported userdata payload");
    a->WriteTypeHandle(data.object.mType);
    out->mState=kTrackOwned;
}
void LoadData(ReadArchive* a,int,RRef* owner,SerConstructResult* out) {         // 0x4e0270
    auto& state=Context(owner);
    auto type=a->ReadTypeHandle().mType;
    if (!state.constructUserData || !type || type->mSize<0 ||
        (!type->mSerLoad && (!type->IsPointer() || !dynamic_cast<BinaryReadArchive*>(a))))
        throw LuaRuntimeError("unsupported userdata type");
    auto* data=state.NewUserData();
    data->object.mType=type;
    state.constructUserData(*data,dynamic_cast<TextReadArchive*>(a)!=nullptr);
    out->SetOwned(REF_Make(data),0);
}
void SaveFields(WriteArchive* a,void* p,int,RRef* owner) {                      // 0x4e2820
    auto& data=*static_cast<UserData*>(p);
    WritePtr(*a,data.metatable,owner);
    a->Write(data.object.mType,data.object.mObj,owner);
}
void LoadFields(ReadArchive* a,void* p,int,RRef* owner) {                       // 0x4e2770
    auto& data=*static_cast<UserData*>(p);
    data.metatable=ReadPtr<SmallTable>(*a,owner);
    a->Read(data.object.mType,data.object.mObj,owner);
}
} // namespace

void RegisterUserData() {
    Define<UserData>("UserData",".?AUUserData@@");
    Construct<UserData>(LoadData,SaveData);
    Fields<UserData>(LoadFields,SaveFields);
}

Value Bridge::CaptureUserData(int index,unsigned depth) {
    size_t bytes=lua_objlen(L,index);
    if (bytes<sizeof(RType*)) throw LuaRuntimeError("missing userdata header");
    auto** header=static_cast<RType**>(lua_touserdata(L,index));
    auto* type=*header;
    const auto& types=RTYPE_GetList();
    if (!type || std::find(types.begin(),types.end(),type)==types.end() ||
        (!type->mSerSave && !type->IsPointer()) ||
        type->mSize<0 || bytes!=sizeof(type)+type->mSize)
        throw LuaRuntimeError("unsupported userdata payload");
    auto* data=state.NewUserData();
    data->object={header+1,type};
    auto result=Value::Reference(Value::Userdata,data);
    captured.emplace(lua_topointer(L,index),result);
    references.try_emplace(data,L,index);
    if (lua_getmetatable(L,index)) {
        data->metatable=static_cast<SmallTable*>(Capture(lua_gettop(L),depth+1).pointer);
        lua_pop(L,1);
    }
    return result;
}

void Bridge::ConstructUserData(UserData& data,bool script) {
    CheckSpace(0);
    auto* type=data.object.mType;
    if (script && !LuaHasUserDataType(L,type))
        throw LuaRuntimeError("userdata type unavailable in this Lua state");
    size_t bytes=sizeof(type)+size_t(type->mSize);
    if (bytes>remaining) throw LuaRuntimeError("userdata archive limit");
    remaining-=bytes;
    auto storage=LuaPushDefault(L,type);
    data.object.mObj=storage.object;
    pendingData.emplace(&data,storage.type);
    references.try_emplace(&data,L,-1);
    lua_pop(L,1);
}

void Bridge::BindUserData(void* id,unsigned depth) {
    // The metatable can point back to its own userdata. Install it once
    // the graph is readable, with the userdata already in the alias map.
    auto pending=pendingData.extract(id);
    if (pending.empty()) return;
    try {
        auto* table=static_cast<UserData*>(id)->metatable;
        if (table) Push(Value::Reference(Value::Table,table),depth+1);
        else lua_pushnil(L);
        lua_setmetatable(L,-2);
    } catch (...) {
        pendingData.insert(std::move(pending));
        throw;
    }
}

Bridge::~Bridge() {
    // An interrupted read may have constructed a payload without
    // installing its Lua finalizer. Its registry reference is still live.
    for (auto [id,header]:pendingData) {
        auto* type=*header;
        *header=nullptr;
        if (type && type->mFuncs[5]) reinterpret_cast<void (*)(void*)>(type->mFuncs[5])(header+1);
    }
}
} // namespace Moho::Kore::detail
