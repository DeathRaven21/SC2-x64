#include "bvser.h"
#include "taskcounts.h"
#include "../tasktypes_fixture.h"
#include <type_traits>

using bvser32::U;
using bvser32::Slot;
struct Stage { U running[2], waiting[2]; bool flag; };
struct Link { U links[2], head, owner, next; };
struct Thread {
    U data[7];
    struct Blank {};
    explicit Thread(Blank) { Call(0x408980, {}, {P(this)}); }
    ~Thread() { Call(0x408570, {}, {P(this)}); }
    Thread(const Thread&) = delete;
};
template<class T> struct Weak {
    U owner, next;
    void Set(T* p) {
        Call(std::is_same_v<T, Thread> ? 0x409d50 : 0x4075c0, {P(this), P(p)});
    }
};
struct Type { U prefix[18], funcs[6], flags; };
struct Ref { void* mObj; Type* mType; };
static Type *stageType, *threadType, *linkType, *weakThreadType, *weakLinkType, *pointerType;
static Type* Lookup(U descriptor) { return reinterpret_cast<Type*>(bvser32::Lookup(descriptor)); }
static void Setup() {
    taskcounts32::Prepare();
    bvser32::Redirect();
    for (U address : {0x406610, 0x4067d0, 0x406860, 0x406ca0, 0x4079c0,
                      0x407fc0, 0x408320, 0x4083b0, 0x408860, 0x408a30,
                      0x409050, 0x408bb0, 0x40a1e0}) Call(address);
    Call(0xb661b0);
    stageType = Lookup(0x151d28c);
    threadType = Lookup(0x151d26c);
    linkType = Lookup(0x151ce30);
    weakThreadType = Lookup(0x151ceb0);
    weakLinkType = Lookup(0x151ce78);
}
static const char* Name(Type* type) {
    return reinterpret_cast<const char*>(Call(Slot(P(type), 3), {0, P(type)}));
}
static unsigned FunctionMask(Type* type) {
    unsigned mask = 0;
    for (unsigned i = 0; i < 6; ++i) mask |= unsigned(type->funcs[i] != 0) << i;
    return mask;
}
static void* Interface(Type* type) {
    U iface = Call(Slot(P(type), 6), {0, P(type)});
    Check(iface == P(type) + 0x64 && iface == Call(Slot(P(type), 7), {0, P(type)}));
    return reinterpret_cast<void*>(iface);
}
static Ref Subscript(void* iface, void* ptr, int index) {
    Ref out{};
    Check(Call(Slot(P(iface), 0), {0, P(iface)}, {P(&out), P(ptr), U(index)}) == P(&out));
    return out;
}
static int Count(void* iface, void* ptr) {
    return int(Call(Slot(P(iface), 1), {0, P(iface)}, {P(ptr)}));
}
static std::string Text(Type* type, void* slot) {
    struct String { U proxy; union { char small[16]; char* heap; }; U size, cap; } out{};
    Ref ref{slot, type};
    Call(Slot(P(type), 4), {0, P(type)}, {P(&out), P(&ref)});
    std::string text(out.cap < 16 ? out.small : out.heap, out.size);
    Call(0x4034a0, {0, P(&out)});
    return text;
}
static void Assign(void* ptr, Ref source) {
    U iface = P(Interface(pointerType));
    U tracked[]{P(source.mObj), P(source.mType), 0, 0, 1};
    Call(Slot(iface, 3), {0, iface}, {P(ptr), P(tracked)});
}
static Ref New(Type* type) {
    Ref out{};
    Check(Call(type->funcs[0], {}, {P(&out)}) == P(&out));
    return out;
}
static Ref CopyNew(Ref source) {
    Ref result{};
    Check(Call(0x40b420, {P(&source)}) == P(source.mObj));
    Check(Call(source.mType->funcs[1], {}, {P(&result), P(&source)}) == P(&result));
    return result;
}
static void Delete(Ref value) { Call(value.mType->funcs[2], {}, {P(value.mObj)}); }
static Ref Construct(Type* type, void* where) {
    Ref result{};
    Check(Call(type->funcs[3], {}, {P(&result), P(where)}) == P(&result));
    return result;
}
static Ref CopyConstruct(void* where, Ref source) {
    Ref result{};
    Check(Call(source.mType->funcs[4], {}, {P(&result), P(where), P(&source)}) == P(&result));
    return result;
}
static void Destroy(Ref value) { Call(value.mType->funcs[5], {}, {P(value.mObj)}); }
static Ref NewThread() {
    U tracked[]{0, 0, 0, 0, 0, 1};
    Call(threadType->prefix[6], {}, {0, 0, 0, P(tracked)});
    Check(tracked[5] == 1 && tracked[4] == 1);
    return {reinterpret_cast<void*>(tracked[0]), reinterpret_cast<Type*>(tracked[1])};
}
static void CheckStage(Stage* s) {
    Check(s->flag && s->running[0] == P(s->running) && s->running[1] == P(s->running));
    Check(s->waiting[0] == P(s->waiting) && s->waiting[1] == P(s->waiting));
}
static void CheckLink(Link* l) {
    Check(l->links[0] == P(l) && l->links[1] == P(l) && !l->head && !l->owner && !l->next);
}
static void* MakeTask(Thread* thread) {
    void* task = std::calloc(1, 0x18);
    Check(Call(0x4080f0, {0, 0, 0, 0, P(task), P(thread)}) == P(task));
    return task;
}
static void DeleteTask(void* task) {
    Check(Slot(P(task), 0) == 0x408130);
    Call(0x408130, {0, P(task)}, {1});
}
static int TaskCount() { return taskcounts32::Count(0x409980); }
static int ThreadCount() { return taskcounts32::Count(0x409ab0); }

static void Archive(Ref stage) {
    const char* path = "tasktypes_orig.tmp";
    FILE* f = std::fopen(path, "w+b");
    Check(f);
    Check(Call(0x40b580, {}, {P(&stage)}) == P(stage.mObj));
    {
        bvser32::Writer out(f);
        out.Write(P(stageType), stage.mObj);
        Call(0xb67050, {P(&stage), 0, 0, 0, 0, P(&out)});
        for (int i = 0; i < 6; ++i) {
            auto* value = i % 3 == 1 ? nullptr : stage.mObj;
            if (i % 3 == 0) Check(Call(0x40b450, {P(&value)}, {P(&out)}) == P(&out));
            if (i % 3 == 1) Call(0x40b4d0, {P(&value), 0, 0, 0, 0, P(&out)});
            if (i % 3 == 2) Check(Call(0x40b550, {0, P(value)}, {P(&out)}) == P(&out));
        }
    }
    pointerType = Lookup(0x151d2ac);
    std::rewind(f);
    {
        bvser32::Reader in(f);
        in.Read(P(stageType), stage.mObj);
        Call(0xb668c0, {0, 0, 0, 0, 0, P(&in)}, {P(&stage)});
        for (int i = 0; i < 6; ++i) {
            U object = ~0u;
            bool null = i % 3 == 1;
            if (i < 3)
                Check(Call(null ? 0x40b430 : 0x40b440, {0, P(&in), 0, 0, 0, P(&object)}) == P(&in));
            else Call(null ? 0x40b4b0 : 0x40b4c0, {0, 0, 0, 0, P(&in), P(&object)});
            Check(object == (null ? 0 : P(stage.mObj)));
        }
        Check(std::fgetc(f) == EOF);
    }
    std::fclose(f);
    std::remove(path);
}

#include "../tasktypes_script.inc"
int main(int argc, char** argv) {
    if (!LoadOriginal(OriginalPath(argc, argv))) return 2;
    return Run(argc > 1 ? std::atoi(argv[1]) : 500);
}
