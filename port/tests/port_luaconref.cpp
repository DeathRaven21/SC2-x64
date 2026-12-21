#include "../src/moho/LuaConsole.h"
#include "gpg/RPointerType.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>

using Handler = Moho::CLuaConOutputHandler;
using Pointer = gpg::RPointerType<Handler>;
using gpg::RType;
using gpg::RRef;
static RType* type;
static RType* pointer;
static void Check(bool ok) { if (!ok) std::abort(); }
struct HandlerGroup {
    Handler data[3]{Handler(Moho::LuaObject{}), Handler(Moho::LuaObject{}), Handler(Moho::LuaObject{})};
    Handler* first() { return data; }
};
static void Setup() {
    Moho::LuaConsole::RegisterReflection();
    type = gpg::RTYPE_Of<Handler>();
    pointer = Pointer::Get();
    Check(type->mSize == sizeof(Handler) && pointer->mSize == sizeof(Handler*));
    Check(pointer->mUnk60 && pointer->IsPointer() == pointer->IsIndexed());
    Check(type->mBases.size() == 1 && type->mBases[0].mType == gpg::RTYPE_Of<gpg::RObject>());
    for (int i = 0; i < 6; ++i) Check(bool(pointer->mFuncs[i]) == (i < 5));
}
static const char* Name(RType* t) { return t->GetName(); }
static RRef PointerRef(Handler** slot, bool) { return Pointer::MakeRef(slot); }
static void* From(RRef ref) { return Pointer::FromRef(ref); }
static RRef ObjectRef(Handler* h) { return Pointer::ObjectRef(h); }
static RRef Derived(Handler* h) {
    auto base = gpg::REF_UpcastStatic({h, type}, gpg::RTYPE_Of<gpg::RObject>());
    Check(base.mObj == static_cast<gpg::RObject*>(h));
    return static_cast<gpg::RObject*>(base.mObj)->GetDerivedObjectRef();
}
static RRef Index(Handler** slot, int index) { return pointer->IsIndexed()->SubscriptIndex(slot, index); }
static int Count(Handler** slot) { return pointer->IsIndexed()->GetCount(slot); }
static void Assign(Handler** slot, RRef ref) {
    gpg::TrackedPointerInfo tracked;
    tracked.mObj = ref.mObj;
    tracked.mType = ref.mType;
    pointer->IsPointer()->AssignPointer(slot, &tracked);
}
static std::string Text(RRef ref) { return pointer->GetLexical(ref); }
static RRef NewSlot() { return pointer->NewRef(); }
static RRef CopyNew(RRef source) {
    RRef out;
    return *reinterpret_cast<RRef* (*)(RRef*, RRef*)>(pointer->mFuncs[1])(&out, &source);
}
static void Delete(RRef value) { value.Delete(); }
static RRef Construct(void* where) {
    RRef out;
    return *reinterpret_cast<RRef* (*)(RRef*, void*)>(pointer->mFuncs[3])(&out, where);
}
static RRef CopyConstruct(void* where, RRef source) {
    RRef out;
    return *reinterpret_cast<RRef* (*)(RRef*, void*, RRef*)>(pointer->mFuncs[4])(&out, where, &source);
}
#include "luaconref_script.inc"

int main(int argc, char** argv) { return Run(argc > 1 ? std::atoi(argv[1]) : 128); }
