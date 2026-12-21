#include "bvser.h"
#include <string>

using bvser32::U;
using bvser32::Slot;
struct Handler { U words[9]; };
struct Type { U vtable, flags, size, data[15], funcs[6], isPointer; };
struct RRef { void* mObj; Type* mType; };
static Type *type, *pointer;
static U iface;
static void Check(bool ok) { if (!ok) std::abort(); }

struct HandlerGroup {
    Handler data[3];
    HandlerGroup() {
        U empty[5]{};
        for (auto& h : data) Call(0x4227a0, {0, 0, 0, 0, P(&h)}, {P(empty)});
    }
    ~HandlerGroup() { for (auto& h : data) Call(0x4228b0, {P(&h)}); }
    Handler* first() { return data; }
};
static void Setup() {
    bvser32::Redirect();
    for (U entry : {0xb5ec70, 0xb5edb0, 0x422910}) Call(entry);
    type = reinterpret_cast<Type*>(bvser32::Lookup(0x152c658));
    pointer = reinterpret_cast<Type*>(Call(0x425120));
    Check(type->size == sizeof(Handler) && pointer->size == sizeof(Handler*));
    iface = Call(Slot(P(pointer), 6), {0, P(pointer)});
    Check(iface == Call(Slot(P(pointer), 7), {0, P(pointer)}) && pointer->isPointer);
    for (int i = 0; i < 6; ++i) Check(bool(pointer->funcs[i]) == (i < 5));
}
static const char* Name(Type* t) { return reinterpret_cast<const char*>(Call(Slot(P(t), 3), {0, P(t)})); }
static RRef PointerRef(Handler** slot, bool second) {
    RRef out;
    Call(second ? 0x425070 : 0x425b20, {P(slot), 0, 0, 0, P(&out)});
    return out;
}
static void* From(RRef ref) { return reinterpret_cast<void*>(Call(0x4250a0, {}, {P(&ref)})); }
static RRef ObjectRef(Handler* h) {
    RRef out;
    Call(0x425ae0, {P(h), 0, 0, 0, P(&out)});
    return out;
}
static RRef Derived(Handler* h) {
    RRef in{h, type}, base{}, out{};
    Call(0xb5ca20, {}, {P(&base), P(&in), bvser32::Lookup(0x151ca8c)});
    Check(P(base.mObj) == P(h) + 0xc);
    Call(Slot(P(base.mObj), 1), {0, P(base.mObj)}, {P(&out)});
    return out;
}
static RRef Index(Handler** slot, int index) {
    RRef out{};
    Call(Slot(iface, 0), {0, iface}, {P(&out), P(slot), U(index)});
    return out;
}
static int Count(Handler** slot) { return int(Call(Slot(iface, 1), {0, iface}, {P(slot)})); }
static void Assign(Handler** slot, RRef ref) {
    U tracked[]{P(ref.mObj), P(ref.mType), 0, 0, 1};
    Call(Slot(iface, 3), {0, iface}, {P(slot), P(tracked)});
}
static std::string Text(RRef ref) {
    struct String { U proxy; union { char small[16]; char* heap; }; U size, cap; } text{};
    Call(Slot(P(pointer), 4), {0, P(pointer)}, {P(&text), P(&ref)});
    std::string result(text.cap < 16 ? text.small : text.heap, text.size);
    Call(0x4034a0, {0, P(&text)});
    return result;
}
static RRef NewSlot() {
    RRef out;
    Call(pointer->funcs[0], {}, {P(&out)});
    return out;
}
static RRef CopyNew(RRef source) {
    RRef out;
    Call(pointer->funcs[1], {}, {P(&out), P(&source)});
    return out;
}
static void Delete(RRef value) { Call(pointer->funcs[2], {}, {P(value.mObj)}); }
static RRef Construct(void* where) {
    RRef out;
    Call(pointer->funcs[3], {}, {P(&out), P(where)});
    return out;
}
static RRef CopyConstruct(void* where, RRef source) {
    RRef out;
    Call(pointer->funcs[4], {}, {P(&out), P(where), P(&source)});
    return out;
}
#include "../luaconref_script.inc"

int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    return Run(argc > 1 ? std::atoi(argv[1]) : 128);
}
