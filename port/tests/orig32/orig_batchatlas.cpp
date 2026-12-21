#include "batchtex.h"
#include "../batchatlas_fixture.h"

using namespace batch32;
using Ptr = Shared<Raw>;
struct Rect { int left, top, right, bottom; };
struct Sheet { U* table; Backing storage; };
using Ref = Shared<Sheet>;

struct SheetControl : Control { Sheet* object; };
static void __thiscall Dispose(Control* self) { delete static_cast<SheetControl*>(self)->object; }
static void __thiscall Destroy(Control* self) { delete static_cast<SheetControl*>(self); }
static bool __thiscall Lock(Sheet* sheet, U* pitch, void** data) {
    return sheet->storage.Lock(*pitch, *data);
}
static void __thiscall Unlock(Sheet* sheet) { sheet->storage.Unlock(); }
static Ref* __thiscall Create(void*, Ref* out, U width, U height, U format) {
    static U slots[9]{}, counts[]{0, P(reinterpret_cast<void*>(Dispose)), P(reinterpret_cast<void*>(Destroy))};
    slots[6] = P(reinterpret_cast<void*>(Lock));
    slots[8] = P(reinterpret_cast<void*>(Unlock));
    out->ptr = new Sheet{slots, Backing(width, height, format, false)};
    out->control = new SheetControl{{P(counts), 1, 1}, out->ptr};
    return out;
}
static U __thiscall Resources(void*) {
    static U slots[18]{}, object = P(slots);
    slots[17] = P(reinterpret_cast<void*>(Create));
    return P(&object);
}
static U slots[15]{};
static struct { U* table; Node listeners; } device{slots, {}};
static U __cdecl Device() { return P(&device); }
static U atlas[0x4c / 4]{};
static void Setup() {
    slots[14] = P(reinterpret_cast<void*>(Resources));
    device.listeners = {&device.listeners, &device.listeners};
    HookJump(0x4332a0, reinterpret_cast<void*>(Device));
    Call(0x44e410, {}, {P(atlas)});
}
static void Teardown() {
    Call(0x44e620, {}, {P(atlas)});
    Check(device.listeners.next == &device.listeners);
}
static void RectOps(Rect a, Rect b) {
    const U x = Call(0x4550b0, {P(&a)});
    const U y = Call(0x4550b0, {P(&b)});
    const U z = Call(0x4550d0, {P(&a), 0, 0, 0, P(&b)});
    std::printf("r%d%d%d ", int(x), int(y), int(z));
}
static bool Valid(const Ptr& ptr) { return ptr.ptr != nullptr; }
static Ptr New(U w, U h, U pad, const Bytes& bytes) {
    Ptr ptr{};
    Call(0x44dc10, {0, w}, {P(&ptr), h, P(bytes.data())});
    ptr.ptr->width -= 2 * pad;
    ptr.ptr->height -= 2 * pad;
    ptr.ptr->border = pad;
    return ptr;
}
static void Drop(Ptr& ptr) { Call(0x44e880, {P(&ptr)}); ptr = {}; }
static void Place(const Ptr& ptr) {
    U result = Call(0x44e6d0, {0, 0, 0, 0, P(atlas)}, {P(&ptr)});
    std::printf("place%u ", ptr.control->strong);
    if (result) floats::Print(*reinterpret_cast<float(*)[4]>(result));
}
static void Show(const Ref& ref) {
    std::printf("sheet%u/%u ", ref.ptr->storage.id, ref.control->strong);
    Call(0x427180, {0, P(&ref)});
}
static void GetSheet() {
    Ref out{};
    Call(0x44ea10, {P(atlas), 0, 0, 0, 0, P(&out)});
    Show(out);
}
static void Clear() { Call(0x44e8c0, {P(atlas)}); }
static void Direct(const Ptr& ptr) {
    float scale[2]{}, bias[2]{};
    Ref out{};
    Call(0x44d020, {0, P(ptr.ptr)}, {P(&out), P(scale), P(bias)});
    Show(out);
    floats::Print(scale);
    floats::Print(bias);
}
static void Broadcast(U type, bool flag) {
    U event[]{type, U(flag)};
    Call(0x434670, {0, 0, 0, 0, P(&device.listeners), P(event)});
}

#include "../batchatlas_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    return Run(argc > 1 ? std::atoi(argv[1]) : 512);
}
