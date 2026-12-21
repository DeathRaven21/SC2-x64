// IdPool registration, RType lifetime and archive data, using the native port.
#include "../src/moho/IdPoolReflect.h"
#include "gpg/Archive.h"
#include "idpoolser_watch.h"
#include <new>

void* operator new(std::size_t size) {
    if (void* p = std::malloc(size ? size : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { ObserveFree(p); }
void operator delete(void* p, std::size_t) noexcept { ObserveFree(p); }

namespace {
using Pool = Moho::IdPool;
gpg::RType* poolType;

struct ProbeType final : gpg::RType {
    const char* GetName() const override { return "probe"; }
};
void Destructors() {
    // Drive the deleting and in-place variants through RObject. Fill both
    // vector members so their release order is observable on this ABI too.
    for (bool heap : {false, true}) {
        alignas(ProbeType) unsigned char bytes[sizeof(ProbeType)];
        ProbeType* obj = heap ? new ProbeType : new (bytes) ProbeType;
        obj->mFields.emplace_back();
        obj->mBases.emplace_back();
        Watch(obj->mFields.data(), obj->mBases.data(), obj);
        gpg::RObject* base = obj;
        if (heap) delete base;
        else base->~RObject();
        FinishWatch();
    }
}

void TypeInfo(gpg::RType* t, int size) {
    unsigned slots = 0;
    for (unsigned i = 0; i < 6; ++i) if (t->mFuncs[i]) slots |= 1u << i;
    const char* name = t->GetName();
    std::printf("%s %d %d %d %x %d %d %d ", name, t->mSize == size, t->mVersion,
                gpg::RTYPE_FindNamed(name) == t, slots, t->mInitStarted && t->mInitFinished,
                t->mSerLoad != nullptr, t->mSerSave != nullptr);
}

Pool* Make(void* place, bool heap) {
    gpg::RRef ref;
    if (heap) ref = poolType->NewRef();
    else {
        using Fn = gpg::RRef* (*)(gpg::RRef*, void*);
        if (reinterpret_cast<Fn>(poolType->mFuncs[3])(&ref, place) != &ref) std::abort();
    }
    if (ref.mType != poolType || (heap ? !ref.mObj : ref.mObj != place)) std::abort();
    return static_cast<Pool*>(ref.mObj);
}
void Drop(Pool* pool, bool heap) {
    if (heap) reinterpret_cast<void (*)(void*)>(poolType->mFuncs[2])(pool);
    else reinterpret_cast<void (*)(void*)>(poolType->mFuncs[5])(pool);
}

void Setup() {
    Destructors();
    Moho::IDPOOL_RegisterReflection();
    Moho::IDPOOL_RegisterReflection();
    auto* counted = gpg::RTYPE_Of<Moho::ThreadSafeCountedObject>();
    poolType = gpg::RTYPE_Of<Pool>();
    TypeInfo(counted, sizeof(Moho::ThreadSafeCountedObject));
    TypeInfo(poolType, sizeof(Pool));
    {
        // End this helper's lifetime while it is still in the list.
        gpg::SerSaveLoadHelper<Pool> temporary(nullptr, nullptr);
    }
    gpg::SER_RunHelpers();
    TypeInfo(poolType, sizeof(Pool));
    std::printf("%d\n", Make(nullptr, false) == nullptr);
    Drop(nullptr, true);
}

unsigned& NextId(Pool* p) { return p->mNextId; }
unsigned Head(Pool* p) { return p->mRecent.mHead; }
unsigned Tail(Pool* p) { return p->mRecent.mTail; }
void ClearRing(Pool* p) { p->mRecent.clear(); }
void Update(Pool* p) { p->Update(); }
void Release(Pool* p, unsigned id) { p->Release(id); }
void AddFree(Pool* p, unsigned id) { p->mReleased.Add(id); }
unsigned Allocate(Pool* p) { return p->Allocate(); }

// The binary stream itself cannot distinguish a signed call from an
// unsigned one. Include the archive dispatch sequence in the transcript.
struct Writer final : gpg::BinaryWriteArchive {
    using BinaryWriteArchive::BinaryWriteArchive;
    void WriteUInt(unsigned v) override { std::putchar('U'); BinaryWriteArchive::WriteUInt(v); }
    void WriteInt(int v) override { std::putchar('I'); BinaryWriteArchive::WriteInt(v); }
};
struct Reader final : gpg::BinaryReadArchive {
    using BinaryReadArchive::BinaryReadArchive;
    void ReadUInt(unsigned* p) override { std::putchar('u'); BinaryReadArchive::ReadUInt(p); }
    void ReadInt(int* p) override { std::putchar('i'); BinaryReadArchive::ReadInt(p); }
};

void Save(FILE* file, Pool* p, unsigned mode) {
    Writer a(std::shared_ptr<FILE>(file, [](FILE*) {}));
    a.Write(poolType, p, nullptr);
    if (!mode) a.Write(poolType, p, nullptr);
    else if (mode <= 2) poolType->mSerSave(&a, p, 0, nullptr);
    else if (mode == 3) {
        const auto ref = gpg::REF_MakeDynamic(p);
        a.WritePointer(ref, gpg::kTrackOwned, nullptr);
        a.WritePointer(ref, gpg::kTrackUnowned, nullptr);
    } else {
        a.WriteInt(static_cast<int>(p->mNextId));
        a.Write(gpg::RTYPE_Of<Moho::BVIntSet>(), &p->mReleased, nullptr);
    }
}
} // namespace

#include "idpoolser_script.inc"

namespace {
SetView View(const Moho::BVIntSet& s) {
    return {s.mFirstWord, static_cast<unsigned>(s.mWords.size()), s.mWords.mStart};
}
SetView Released(Pool* p) { return View(p->mReleased); }
SetView Recent(Pool* p, unsigned i) { return View(p->mRecent.Item(i)); }

void Load(FILE* file, Pool* p, unsigned mode) {
    Reader a(std::shared_ptr<FILE>(file, [](FILE*) {}));
    a.Read(poolType, p, nullptr);
    Trace(p);
    if (!mode) a.Read(poolType, p, nullptr);
    else if (mode <= 2) poolType->mSerLoad(&a, p, 0, nullptr);
    else if (mode == 3) {
        auto* first = a.ReadPointer(nullptr);
        auto* again = a.ReadPointer(nullptr);
        std::printf("%d %d %d ", first == again, first->mType == poolType, first->mState);
        Trace(static_cast<Pool*>(first->mObj));
    } else {
        int next = 0;
        a.ReadInt(&next);
        p->mNextId = static_cast<unsigned>(next);
        a.Read(gpg::RTYPE_Of<Moho::BVIntSet>(), &p->mReleased, nullptr);
    }
}
} // namespace

int main(int argc, char** argv) {
    return Run(argc > 1 ? std::atoi(argv[1]) : 4096, "idpoolser_port.tmp");
}
