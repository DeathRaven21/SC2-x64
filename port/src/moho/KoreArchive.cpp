#include "KoreArchiveInternal.h"
#include "../gpg/FloatMath.h"
#include <sstream>

namespace Moho::Kore {
using namespace detail;

Value Value::Integer(int i) {
    Value v;
    v.tag=Boolean;
    v.boolean=i;
    return v;
}
Value Value::Numeric(float f) {
    Value v;
    v.tag=Number;
    v.number=f;
    return v;
}
Value Value::Reference(int type,void* p) {
    Value v;
    v.tag=type;
    v.pointer=p;
    return v;
}

InternString* State::Intern(const std::string& s) {
    auto [it,inserted]=mStrings.try_emplace(s);
    if (inserted) it->second.bytes=s;
    return &it->second;
}
SmallTable* State::NewTable(unsigned arraySize,unsigned hashSize) {
    auto& t=mTables.emplace_back();
    t.arraySize=arraySize;
    t.hashSize=hashSize;
    return &t;
}
unsigned SmallTable::HashHint(unsigned hashSize) {
    unsigned v=hashSize^0x80000000u;
    return v ? v-1 : 0;
}
unsigned SmallTable::SizeFromHint(unsigned hint) {
    // ed4c70 takes ceil(log2(hint)), ed3170 leaves the zero hint empty.
    if (hint>(1u<<24)) throw std::runtime_error("Lua table overflow");
    unsigned size=hint ? 1 : 0;
    while (size<hint) size*=2;
    return 0x80000000u|size;
}
void State::Name(Value value,const std::string& name) {
    if (!value.pointer || value.tag<Value::Table || value.tag>Value::CFunction)
        throw std::invalid_argument("Lua registration requires an object");
    mObjects[name]=value;
    mNames[value.pointer]=Intern(name);
}
InternString* State::NameOf(void* p) const {
    auto it=mNames.find(p);
    return it==mNames.end() ? nullptr : it->second;
}
Value State::Lookup(const InternString* name) const {
    if (!name) return {};
    auto it=mObjects.find(name->bytes);
    if (it!=mObjects.end()) return it->second;
    return resolveName ? resolveName(name->bytes) : Value{};
}

namespace {
// The VM interns strings at construction. No field payload follows.
void SaveString(WriteArchive* a,void* p,int,RRef*,SerSaveConstructResult* out) { // 0x4de790
    a->WriteString(static_cast<InternString*>(p)->bytes);
    out->mState=kTrackOwned;
}
void LoadString(ReadArchive* a,int,RRef* owner,SerConstructResult* out) {        // 0x4de8b0
    std::string bytes;
    a->ReadString(&bytes);
    out->SetOwned(REF_Make(Context(owner).Intern(bytes)),0);
}

void SaveTable(WriteArchive* a,void* p,int,RRef* owner,SerSaveConstructResult* out) { // 0x4dec30
    auto& table=*static_cast<SmallTable*>(p);
    auto* name=Context(owner).NameOf(p);
    a->WriteBool(name!=nullptr);
    if (name) {
        WritePtr(*a,name,owner);
        out->mSaveFields=false;
    } else {
        a->WriteUInt(table.arraySize);
        a->WriteUInt(table.hashSize);
    }
    out->mState=kTrackOwned;
}
void LoadTable(ReadArchive* a,int,RRef* owner,SerConstructResult* out) {         // 0x4ded80
    auto& state=Context(owner);
    bool named=false;
    a->ReadBool(&named);
    if (named) {
        auto value=state.Lookup(ReadPtr<InternString>(*a,owner));
        auto* t=value.tag==Value::Table ? static_cast<SmallTable*>(value.pointer) : nullptr;
        out->SetOwned(REF_Make(t),1);
    } else {
        unsigned arraySize=0,hashSize=0;
        a->ReadUInt(&arraySize);
        a->ReadUInt(&hashSize);
        out->SetOwned(REF_Make(state.NewTable(arraySize,SmallTable::SizeFromHint(SmallTable::HashHint(hashSize)))),0);
    }
}
void SaveEntries(WriteArchive* a,void* p,int,RRef* owner) {                    // 0x4e1340
    auto& table=*static_cast<SmallTable*>(p);
    WritePtr(*a,table.metatable,owner);
    for (auto& item:table.entries) {
        WriteValue(*a,item.first,owner);
        WriteValue(*a,item.second,owner);
    }
    Value end;
    WriteValue(*a,end,owner);
}
void LoadEntries(ReadArchive* a,void* p,int,RRef* owner) {                     // 0x4e1130
    auto& table=*static_cast<SmallTable*>(p);
    // A table value can load a reflected C++ object, which in turn
    // restores its LuaObject by looking up this very table. Keep one
    // identity for that cycle and publish its fields once complete.
    std::function<void()> complete;
    {
        struct Reading {
            SmallTable& table;
            ~Reading() { table.onRead=nullptr; }
        } reading{table};
        table.onRead=&complete;
        table.metatable=ReadPtr<SmallTable>(*a,owner);
        for (;;) {
            auto key=ReadValue(*a,owner);
            if (!key.tag) break;
            auto value=ReadValue(*a,owner);
            table.entries.emplace_back(key,value);
        }
    }
    if (complete) complete();
}

void SaveObject(WriteArchive* a,void* p,int,RRef* owner) {                     // 0x4e0e70
    auto& v=*static_cast<Value*>(p);
    if (v.tag>=Value::Table && v.tag<=Value::CFunction) {
        if (auto* name=Context(owner).NameOf(v.pointer)) {
            a->WriteInt(Value::Named);
            WritePtr(*a,name,owner);
            return;
        }
    }
    a->WriteInt(v.tag);
    switch (v.tag) {
    case Value::Boolean: a->WriteInt(v.boolean); break;
    case Value::Number: a->WriteFloat(LoadX87(v.number)); break;
    case Value::String: WritePtr(*a,static_cast<InternString*>(v.pointer),owner); break;
    case Value::Table: WritePtr(*a,static_cast<SmallTable*>(v.pointer),owner); break;
    case Value::Function: WritePtr(*a,static_cast<KoreClosure*>(v.pointer),owner); break;
    case Value::Thread: WritePtr(*a,static_cast<State*>(v.pointer),owner); break;
    case Value::Userdata: WritePtr(*a,static_cast<UserData*>(v.pointer),owner); break;
    case Value::CFunction: WriteNativeClosure(*a,v.pointer,owner); break;
    }
}
void LoadObject(ReadArchive* a,void* p,int,RRef* owner) {                      // 0x4e0cf0
    auto& v=*static_cast<Value*>(p);
    v={};
    a->ReadInt(&v.tag);
    switch (v.tag) {
    case Value::Named: v=Context(owner).Lookup(ReadPtr<InternString>(*a,owner)); break;
    case Value::Boolean: a->ReadInt(&v.boolean); break;
    case Value::Number: a->ReadFloat(&v.number); break;
    case Value::String: v.pointer=ReadPtr<InternString>(*a,owner); break;
    case Value::Table: v.pointer=ReadPtr<SmallTable>(*a,owner); break;
    case Value::Function: v.pointer=ReadPtr<KoreClosure>(*a,owner); break;
    case Value::Thread: v.pointer=ReadPtr<State>(*a,owner); break;
    case Value::Userdata: v.pointer=ReadPtr<UserData>(*a,owner); break;
    }
}

// Reject unsupported type names before the generic archive can invoke an
// unrelated engine constructor. Malformed input must terminate the read.
class StackReader final : public TextReadArchive {
    int next=0;
    unsigned depth=0;
public:
    using TextReadArchive::TextReadArchive;
    void Reset(bool error) override {
        if (error) throw std::runtime_error("invalid serialized Lua value");
        TextReadArchive::Reset(false);
    }
    int NextToken() override {
        auto token=TextReadArchive::NextToken();
        if (token==kTokenObject || token==kTokenNewObject) {
            if (++depth>256) throw std::runtime_error("Lua archive nesting limit");
            // ReadArchive::Read already verifies the exact type supplied by
            // its caller for inline values, including nested userdata fields.
            // A pointer record chooses its own constructor and needs a check.
            if (token==kTokenNewObject) next=token;
        } else if (token==kTokenEnd && depth) --depth;
        return token;
    }
    void ReadInt(int* out) override {
        TextReadArchive::ReadInt(out);
        if (!next || *out==-1) return;
        if (*out<0 || size_t(*out)>=mTypes.size())
            throw std::runtime_error("invalid Lua archive type index");
        auto* type=mTypes[size_t(*out)].mType;
        if (type!=RTYPE_Of<SmallTable>() && type!=RTYPE_Of<InternString>() &&
            type!=RTYPE_Of<KoreClosure>() && type!=RTYPE_Of<Method>() && type!=RTYPE_Of<UpValue>() &&
            type!=RTYPE_Of<State>() && type!=RTYPE_Of<UserData>())
            throw std::runtime_error("unexpected Lua archive type index");
        next=0;
    }
    void ReadString(std::string* out) override {
        TextReadArchive::ReadString(out);
        if (!next) return;
        if (*out!="InternString" && *out!="SmallTable" && *out!="KoreClosure" &&
            *out!="Method" && *out!="UpValue" && *out!="lua_State" && *out!="UserData")
            throw std::runtime_error("unexpected Lua archive type");
        next=0;
    }
};
} // namespace

// The original has a cclosure descriptor but no registered RType.
gpg::RRef detail::NativeClosureRef(void* p) { return {p,nullptr}; }
void detail::WriteNativeClosure(WriteArchive& a,void* p,RRef* owner) {
    auto ref=NativeClosureRef(p);
    // Named functions took the -2 branch. Only an existing pointer or a
    // null record can be written without a native function serializer.
    if (p && !a.mPointers.count(ref)) throw std::runtime_error("unregistered native Lua function");
    a.WritePointer(ref,kTrackUnowned,owner);
}

void RegisterTypes() {
    Define<State>("lua_State",".?AUlua_State@@");
    Define<Value>("KoreObject",".?AUKoreObject@@");
    Define<InternString>("InternString",".?AUInternString@@");
    Define<SmallTable>("SmallTable",".?AVSmallTable@SmallTableCode@Kore@@");
    Fields<Value>(LoadObject,SaveObject);
    Construct<InternString>(LoadString,SaveString);
    Fields<InternString>([](ReadArchive*,void*,int,RRef*){},[](WriteArchive*,void*,int,RRef*){});
    Construct<SmallTable>(LoadTable,SaveTable);
    Fields<SmallTable>(LoadEntries,SaveEntries);
    RegisterFunctions();
    RegisterThreads();
    RegisterUserData();
    SER_RunHelpers();
}
void WriteValue(WriteArchive& a,Value& value,RRef* owner) {
    a.Write(RTYPE_Of<Value>(),&value,owner);
}
Value ReadValue(ReadArchive& a,RRef* owner) {
    Value result;
    a.Read(RTYPE_Of<Value>(),&result,owner);
    return result;
}
void Save(WriteArchive& a,State& state) {
    RegisterTypes();
    auto owner=REF_Make(&state);
    for (auto& item:state.stack) {
        if (!item.tag) break;
        WriteValue(a,item,&owner);
    }
    Value end;
    RRef empty;
    WriteValue(a,end,&empty);
}
void Load(ReadArchive& a,State& state) {
    RegisterTypes();
    auto owner=REF_Make(&state);
    std::vector<Value> pending;
    for (;;) {
        auto value=ReadValue(a,&owner);
        if (!value.tag) break;
        pending.push_back(value);
    }
    state.stack.swap(pending);
}
std::string ToString(State& state) {
    auto stream=std::make_shared<std::stringstream>();
    TextWriteArchive a(stream);
    Save(a,state);
    return stream->str();
}
void FromString(State& state,const std::string& bytes) {
    auto stream=std::make_shared<std::stringstream>(bytes);
    StackReader a(stream);
    Load(a,state);
}

} // namespace Moho::Kore
