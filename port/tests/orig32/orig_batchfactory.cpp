#include "bvser.h"
#include "batchtex.h"
#include "../batchfactory_fixture.h"

using namespace batch32;
using Ref = Shared<Data>;
struct Factory { U table, type, preload; };
static Factory* active;
static U type;
static U host;
static void __thiscall Register(void* self, Factory* factory) {
    Check(!active && factory->table == 0x1346538 && self == &host);
    active = factory;
    std::printf("register ");
}
static void __stdcall Unregister(Factory* factory) {
    Check(active == factory && factory->table == 0x1346538);
    active = nullptr;
    std::printf("unregister ");
}

extern "C" __attribute__((used)) U __cdecl GetData(U out, const char* path, U flags, U t) {
    Check(active && active->type == t);
    Lookup(path, flags);
    return Call(0x44ff20, {0, P(active)}, {out, P(path), t});
}
static __attribute__((naked)) void GetResource() {
    asm volatile("pushl 12(%esp)\n\tpushl 12(%esp)\n\tpushl 12(%esp)\n\tpushl %esi\n\t"
                 "call _GetData\n\taddl $16,%esp\n\tret");
}
extern "C" __attribute__((used)) U __cdecl ReadData(U out, const char* path) {
    Read(path);
    return Call(0xb5abb0, {0, U(file.size())}, {out, P(file.data())});
}
static __attribute__((naked)) void ReadFileView() {
    asm volatile("pushl 4(%esp)\n\tpushl %esi\n\tcall _ReadData\n\taddl $8,%esp\n\tret");
}

static void Setup() {
    bvser32::Redirect();
    HookJump(0x4d6570, reinterpret_cast<void*>(Register));
    HookJump(0x4d6640, reinterpret_cast<void*>(Unregister));
    HookJump(0x4d86c0, reinterpret_cast<void*>(GetResource));
    HookJump(0x475430, reinterpret_cast<void*>(ReadFileView));
    bvser32::Word(0x18ca4b4) = P(&host);
    static U gal = 0x13a71d4;
    bvser32::Word(0x18f3238) = P(&gal);

    Call(0x44d660);
    Factory base{};
    Call(0x44edc0, {0, 0, 0, 0, P(&base)});
    Check(active == &base && base.table == 0x1340724);
    Call(0x44ee00, {P(&base)});
    Call(0x44ed20);
    Check(active && P(active) == bvser32::Word(0x18ca480) && active->table == 0x1340704);
    Call(0x44fe00, {0, P(active)});
    type = bvser32::Lookup(0x152dacc);
    Check(type == 0x18ccca8 && type == active->type && type == active->preload);
    Check(bvser32::Word(type + 8) == sizeof(Data));
    std::printf("%s\n", reinterpret_cast<const char*>(Call(0x44d6d0, {0, type})));
}
static void Teardown() {
    const U saved = P(active);
    Call(0x44ee00, {saved});
    Call(0xbbc8a0, {}, {saved});
    Check(!active);
    Call(0x44d6e0, {0, type}, {0});
}
static void Emit(const Ref& ref) {
    std::printf("n%u ", ref.control ? ref.control->strong : 0u);
    if (ref.ptr) {
        std::printf("%u/%u ", ref.ptr->width, ref.ptr->height);
        Dump(ref.ptr->first, ref.ptr->last - ref.ptr->first);
    }
}
static void Exercise(const char* path) {
    Ref loaded{}, staged{}, finished{}, empty{};
    Call(0x4538c0, {}, {P(&loaded), P(path)});
    Emit(loaded);
    Call(0x44ffd0, {0, P(active)}, {P(&staged), P(path), type});
    if (staged.control) ++staged.control->strong;
    Call(0x450080, {0, P(active)},
         {P(&finished), P(path), type, P(staged.ptr), P(staged.control), type});
    Check(staged.ptr == finished.ptr && staged.control == finished.control);
    Emit(finished);
    Call(0x44da50, {P(&staged)});
    Emit(finished);
    Call(0x44ff20, {0, P(active)}, {P(&empty), 0, type});
    Check(!empty.ptr && !empty.control);
    Call(0x44da50, {P(&finished)});
    Call(0x44da50, {P(&loaded)});
}

#include "../batchfactory_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    return Run(argc > 1 ? std::atoi(argv[1]) : 128);
}
