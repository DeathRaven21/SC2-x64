#include "bvser.h"
#include "../animtex_fixture.h"

using bvser32::U;
struct String {
    U proxy;
    union { char small[16]; char* data; };
    U size, capacity;
    const char* text() const { return capacity < 16 ? small : data; }
};
struct Control { U* vtable; U strong, weak; };
struct Frame { U id; Control* control; };
struct Anim { U vt, count, proxy; Frame *first, *last, *end; String name; };
static_assert(sizeof(Anim) == 0x34);
using Ptr = Anim*;

static void __thiscall Dispose(Control* self) {
    Check(!self->strong && self->weak == 1 && live);
    --live;
}
static void __thiscall Destroy(Control* self) {
    Check(!self->strong && !self->weak);
    delete self;
}
static Frame* __thiscall Load(void*, Frame* out, const char* name, U options, U fallback) {
    static U vtable[]{0, P(reinterpret_cast<void*>(Dispose)), P(reinterpret_cast<void*>(Destroy))};
    out->id = RecordLoad(name, options, fallback != 0);
    out->control = out->id ? new Control{vtable, 1, 1} : nullptr;
    return out;
}
static U __thiscall Resources(void*) {
    static U table[11]{};
    static U device = P(table);
    table[10] = P(reinterpret_cast<void*>(Load));
    return P(&device);
}
static bool __thiscall FileExists(void*, const char* name, U flags) { return Exists(name, flags != 0); }
static void __cdecl Once() {}
static void Setup() {
    bvser32::Redirect();
    U object = Call(0xefe00e, {}, {8});
    Call(0x429210, {object});
    Check(bvser32::Word(object) == 0x133bcb4 && !bvser32::Word(object + 4));
    Call(0x429110, {object});
    Call(0x429110, {object});
    Call(0x429100, {0, object});
    Check(bvser32::Word(object + 4) == 1);
    Call(0x429100, {0, object});
    Call(0x1063820);
    static U provider[15]{}, fileTable[6]{}, resolver = P(fileTable), fileSystem[23]{};
    provider[14] = P(reinterpret_cast<void*>(Resources));
    fileTable[5] = P(reinterpret_cast<void*>(FileExists));
    fileSystem[22] = P(&resolver);
    bvser32::Word(0x1937314) |= 1;
    bvser32::Word(0x18f9760) = P(provider);
    bvser32::Word(0x18ca488) = P(fileSystem);
    HookJump(0x47b920, reinterpret_cast<void*>(Once));
}
static void Teardown() { Check(!bvser32::Word(0x18ccad4)); Call(0x1099720); }
static void Increment(const char* name) {
    String value{};
    value.capacity = 15;
    Call(0x405770, {0, P(&value)}, {P(name), U(std::strlen(name))});
    U result = Call(0x426b90, {0, 0, 0, 0, P(&value)});
    std::printf("N(%d,%s)", int(result & 255), value.text());
    Call(0x4034a0, {0, P(&value)});
}
static void Numbers(float value, float divisor) {
    floats::Print(float(CallF(0x429140, {}, {floats::Bits(value), floats::Bits(divisor)})));
    floats::Print(CallSSE(0x429160, {}, {floats::Bits(value), floats::Bits(divisor)}));
}
static void Vertex(float* p, unsigned color, float* uv) {
    U data[6]{};
    Call(0x4292c0, {0, P(p), P(uv)}, {P(data), color});
    floats::Print(data);
}
static Ptr Get(const char* key) {
    Ptr out = nullptr;
    Call(0x426e10, {}, {P(&out), P(key)});
    return out;
}
static std::string Name(Ptr p) { return p->name.text(); }
static unsigned Count(Ptr p) { return p->count; }
static unsigned Frames(Ptr p) { return unsigned(p->last - p->first); }
static void Drop(Ptr& p) { Call(0x427860, {0, 0, 0, 0, P(&p)}); Check(!p); }
static void Fetch(Ptr p, float value) {
    Frame frame{}, copy{}, other{};
    Call(0x4271c0, {0, 0, 0, 0, P(&frame), P(p)}, {floats::Bits(value)});
    Call(0x427270, {0, P(&copy)}, {P(&frame)});
    Call(0x428eb0, {P(&copy), 0, 0, 0, P(&other)});
    std::printf(" F%u/%u", frame.id, frame.control ? frame.control->strong : 0);
    Call(0x427180, {0, P(&copy)});
    Call(0x427180, {0, P(&other)});
    Call(0x427180, {0, P(&frame)});
}
#include "../animtex_script.inc"

int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    return Run(argc > 1 ? std::atoi(argv[1]) : 448);
}
