#include "lua_stack.h"
#include "classic_locale.h"
#include "console_output.h"
#include "bvser.h"
#include <cstdio>

using namespace luastack32;
static Stack state;
static U add, removeEntry;
static int padding;
struct Object { U wrapper; Slot value; U next, prev; };
struct User { U header[2], type, pointer; };
static User users[3];
static unsigned creating;
static U meta;
#define Check(test) do { if (!(test)) { std::fprintf(stderr, "line %d failed %s\n", __LINE__, #test); std::abort(); } } while (0)
static bool Observe(unsigned, const char*);
static Object* MakeObject(Object* out, Slot value) {
    *out = {};
    Call(0x426950, {0, P(out)}, {P(state.wrapper)});
    out->value = value;
    return out;
}

// Only VM allocation, table access, metatable lookup and the actual script
// execution are simulated. The binder, ring and reflected copy run in place.
static void* __cdecl NewUser(Stack* stack, U size) {
    Check(stack == &state && size == 8 && creating);
    auto& user = users[creating];
    user = {};
    stack->Push({7, P(&user)});
    return &user.type;
}
static Object* __cdecl MakeTable(Object* out, U wrapper) {
    Check(wrapper == P(state.wrapper));
    return MakeObject(out, {5, P(&meta)});
}
static Object* __stdcall Factory(U* factory, Object* out) {
    Check(P(factory) == 0x1577cb4);
    auto create = bvser32::Slot(P(factory), 0);
    Call(create, {0, P(factory)}, {P(out), P(state.wrapper)});
    return out;
}
static void __cdecl SetMeta(Stack* stack, Slot* obj, Slot* table) {
    Check(stack == &state && obj->tag == 7 && table->tag == 5 && table->value == P(&meta));
    reinterpret_cast<User*>(obj->value)->header[1] = table->value;
}
static Object* __thiscall Field(Object* object, Object* out, const char* key) {
    Check(!std::strcmp(key, "_c_object") && object->value.tag == 5);
    return MakeObject(out, {7, object->value.value});
}
static int __cdecl PCall(Stack* s, U args, U results, U error) {
    Check(s == &state && args == 1 && !results && !error && state.Top() == padding + 2);
    Slot function = state.Item(padding + 1), text = state.Item(padding + 2);
    Check(function.tag == 9 || function.tag == 10);
    bool ok = Observe(function.value, text.Text());
    state.SetTop(padding);
    if (!ok) state.Push(state.String("receiver error"));
    return !ok;
}
static void __cdecl ThrowError(Stack* s) {
    Check(s == &state && state.Top() == padding + 1);
    std::printf("error(%s)", state.Item(padding + 1).Text());
    state.SetTop(padding);
}
static void Setup() {
    bvser32::Redirect();
    console32::PrepareOutput();
    PrepareStack();
    state.global[0x12c / 4] = P(state.state);
    HookJump(0xed0070, reinterpret_cast<void*>(NewUser));
    HookJump(0x5090f0, reinterpret_cast<void*>(MakeTable));
    HookJump(0x500cb0, reinterpret_cast<void*>(Factory));
    HookJump(0xed6930, reinterpret_cast<void*>(SetMeta));
    HookJump(0xecbce0, reinterpret_cast<void*>(Field));
    HookJump(0xececf0, reinterpret_cast<void*>(PCall));
    HookJump(0xed0e50, reinterpret_cast<void*>(ThrowError));
    for (U entry : {0xb5ec70, 0xb5edb0, 0x422910, 0x417a30}) Call(entry);
    for (U entry : {0x422a60u, 0x422c60u}) {
        U previous = bvser32::Word(0x1528298);
        auto* def = reinterpret_cast<U*>(Call(entry));
        Check(def[4] == previous && !def[6] && bvser32::Word(0x1528298) == P(def));
        std::printf("%s %s %s\n", reinterpret_cast<char*>(def[1]), reinterpret_cast<char*>(def[2]),
                    reinterpret_cast<char*>(def[3]));
        if (entry == 0x422a60) add = def[5];
        else removeEntry = def[5];
    }
}
static void Pad(int n) {
    padding = n;
    state.SetTop(n);
}
static bool Subscribe(unsigned id, bool script) {
    state.SetTop(0);
    creating = id;
    if (id) state.Push({script ? 9u : 10u, id});
    else state.Push(Slot::Number(42));
    int results = state.Invoke(add);
    if (results) {
        Check(results == 1 && state.Top() == 2 && state.Item(2).value == P(users + id));
        Check(users[id].type == 0x19354d0 && users[id].pointer && users[id].header[1] == P(&meta));
    }
    state.SetTop(padding);
    return results != 0;
}
static void Emit(const char* message) {
    Call(0x420b30, {}, {P("%s"), P(message)});
    Check(state.Top() == padding);
}
static void Unsubscribe(unsigned id, unsigned how) {
    state.SetTop(0);
    if (how == 0) state.Push({7, P(users + id)});
    if (how == 1) state.Push({5, P(users + id)});
    if (how == 2) state.Push({2, P(&users[id].type)});
    Check(!state.Invoke(removeEntry));
    state.SetTop(padding);
}
static void CheckIdle() {
    Check(!state.global[0x134 / 4] && bvser32::Word(0x1527854) == 0x1527854);
    state.SetTop(0);
}
#include "../luaconsole_script.inc"

int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    ClassicLocale32 locale;
    return Run(argc > 1 ? std::atoi(argv[1]) : 256);
}
