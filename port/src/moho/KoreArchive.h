#pragma once
#include "gpg/Archive.h"
#include <cstdint>
#include <deque>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

// Archive-facing values in the original LuaPlus VM. A graph owns all nodes,
// including cycles. Only the tag and type-specific payload go on the wire.
namespace Moho::Kore {

struct InternString { std::string bytes; };
struct SmallTable;
struct Value {
    enum Tag : int {
        Named=-2,Nil=0,Boolean=1,Number=3,String=4,Table=5,
        Userdata=7,Thread=8,Function=9,CFunction=10
    };
    int tag=Nil;
    int boolean=0;
    float number=0;
    void* pointer=nullptr;
    static Value Integer(int);
    static Value Numeric(float);
    static Value Reference(int tag,void* pointer);
};
struct SmallTable {
    unsigned arraySize=0;
    unsigned hashSize=0x80000000u;
    SmallTable* metatable=nullptr;
    std::vector<std::pair<Value,Value>> entries;
    // Non-owning, installed only while LoadEntries is building this table.
    std::function<void()>* onRead=nullptr;
    static unsigned HashHint(unsigned hashSize);                              // 0x4dee2a
    static unsigned SizeFromHint(unsigned hint);                              // 0xed5330
};

struct UpValue {
    Value value;
    // A reflected task inside this value can already reference its cell.
    // Installed only while the archive is reading the contained value.
    std::function<void()>* onRead=nullptr;
};
struct Method {
    struct Local { InternString* name=nullptr; int first=0,last=0; };
    unsigned char nups=0,parameters=0,vararg=0,maxStack=0;
    unsigned firstLine=0,lastLine=0;
    std::vector<Value> constants;
    std::vector<uint32_t> code;
    std::vector<Method*> methods;
    std::vector<uint32_t> lines;
    std::vector<Local> locals;
    std::vector<InternString*> upvalueNames;
    InternString* source=nullptr;
};
struct KoreClosure {
    Method* method=nullptr;
    Value environment;
    unsigned char flags=0;
    std::vector<UpValue*> upvalues;
    // Re-entrant reads may ask for the closure while its environment or
    // captured cells are still being loaded. This pointer stays off disk.
    std::function<void()>* onRead=nullptr;
};

struct UserData {
    gpg::RRef object;
    SmallTable* metatable=nullptr;
};
struct CallFrame {
    int callerBase=0;
    int instruction=-1;
    int tailCalls=0;
    int results=-1;
};
struct ThreadData {
    int status=0;
    unsigned capacity=50;
    int base=0;
    bool allocated=true;
    Value globals;
    std::vector<CallFrame> frames;
    std::vector<std::pair<int,UpValue*>> open;
    // A suspended frame can hold a reflected reference to its own thread.
    // This read callback is transient and never serialized.
    std::function<void()>* onRead=nullptr;
};
struct State {
    State()=default;
    State(const State&)=delete;
    State& operator=(const State&)=delete;

    InternString* Intern(const std::string&);
    SmallTable* NewTable(unsigned arraySize,unsigned hashSize);
    KoreClosure* NewFunction() { return &mFunctions.emplace_back(); }
    UpValue* NewUpValue() { return &mUpValues.emplace_back(); }
    Method* NewMethod() { return &mMethods.emplace_back(); }
    State* NewThread() {
        mThreads.push_back(std::make_unique<State>());
        return mThreads.back().get();
    }
    UserData* NewUserData() { return &mUserData.emplace_back(); }
    std::function<void(UserData&,bool)> constructUserData;
    ThreadData thread;
    void Name(Value object,const std::string& name);
    InternString* NameOf(void* object) const;                                 // 0x4de2a0
    Value Lookup(const InternString*) const;                                  // 0x4de230
    std::function<Value(const std::string&)> resolveName;
    std::vector<Value> stack;
private:
    std::unordered_map<std::string,InternString> mStrings;
    std::deque<SmallTable> mTables;
    std::deque<KoreClosure> mFunctions;
    std::deque<UpValue> mUpValues;
    std::deque<Method> mMethods;
    std::deque<UserData> mUserData;
    std::vector<std::unique_ptr<State>> mThreads;
    std::unordered_map<void*,InternString*> mNames;
    std::unordered_map<std::string,Value> mObjects;
};

void RegisterTypes();
void WriteValue(gpg::WriteArchive&,Value&,gpg::RRef* owner);
Value ReadValue(gpg::ReadArchive&,gpg::RRef* owner);
void Save(gpg::WriteArchive&,State&);
void Load(gpg::ReadArchive&,State&);
std::string ToString(State&);                                                 // 0x4dd050
void FromString(State&,const std::string&);                                   // 0x4dd450

} // namespace Moho::Kore
