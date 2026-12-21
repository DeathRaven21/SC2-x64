// 0x4034e0 .. 0x404395. The two type objects use the native RType and
// RObject destructors (0x4032e0, 0x4031e0) to release fields, then bases.
#include "IdPoolReflect.h"
#include "gpg/Archive.h"
#include <new>

namespace Moho {

struct ThreadSafeCountedObjectTypeInfo final : gpg::RType {
    ThreadSafeCountedObjectTypeInfo() { // 0x4034e0
        gpg::RTYPE_Register(&typeid(ThreadSafeCountedObject), this, ".?AVThreadSafeCountedObject@Moho@@");
    }
    void Init() override { // 0x403540
        mSize = sizeof(ThreadSafeCountedObject);
        Finish();
    }
    const char* GetName() const override { return "ThreadSafeCountedObject"; } // 0x403550
};

struct IdPoolTypeInfo final : gpg::RType {
    IdPoolTypeInfo() { gpg::RTYPE_Register(&typeid(IdPool), this, ".?AVIdPool@Moho@@"); } // 0x403660
    void Init() override { // 0x4036c0
        mSize = sizeof(IdPool);
        mFuncs[0] = reinterpret_cast<void*>(&New);
        mFuncs[3] = reinterpret_cast<void*>(&Construct);
        mFuncs[2] = reinterpret_cast<void*>(&Delete);
        mFuncs[5] = reinterpret_cast<void*>(&Destroy);
        Finish();
    }
    const char* GetName() const override { return "IdPool"; } // 0x4036f0

    // 0x403fe0 compares two IdPool type descriptors. IdPool has no virtual
    // functions, so the static type is used even for a null reference.
    static gpg::RRef* New(gpg::RRef* out) { // 0x403d80
        *out = gpg::REF_MakeDynamic(new IdPool);
        return out;
    }
    static void Delete(void* p) { delete static_cast<IdPool*>(p); } // 0x403e00
    static gpg::RRef* Construct(gpg::RRef* out, void* place) { // 0x403e40, 0x403f90
        IdPool* pool = place ? new (place) IdPool : nullptr;
        *out = gpg::REF_MakeDynamic(pool);
        return out;
    }
    static void Destroy(void* p) { static_cast<IdPool*>(p)->~IdPool(); } // 0x403ea0
};

struct IdPoolSerializer final : gpg::SerSaveLoadHelper<IdPool> {
    IdPoolSerializer() : SerSaveLoadHelper(Load, Save) {} // 0x403a30, Init at 0x403c40

    // 0x403a10 -> 0x404180 (ecx = archive, edx = pool). Loading into an
    // existing pool leaves its ring of recent releases intact.
    static void Load(gpg::ReadArchive* a, void* obj, int, gpg::RRef*) {
        auto& pool = *static_cast<IdPool*>(obj);
        a->ReadUInt(&pool.mNextId);
        gpg::RRef owner;
        a->Read(gpg::RTYPE_Of<BVIntSet>(), &pool.mReleased, &owner);
    }

    // 0x403a20 / 0x403f80 -> 0x4041f0 (stack = pool, archive). The stream
    // collapses every period into the free set without advancing the live pool.
    static void Save(gpg::WriteArchive* a, void* obj, int, gpg::RRef*) {
        auto& pool = *static_cast<IdPool*>(obj);
        BVIntSet released(pool.mReleased);
        for (const BVIntSet& period : pool.mRecent) released.AddAll(period);

        // The comparison at 0x404291 is signed. Erase even when no top id
        // was returned, since the set can contain values above the limit.
        int next = static_cast<int>(pool.mNextId);
        while (next > 0 && released.Contains(static_cast<unsigned>(next - 1))) --next;
        released.EraseRange(released.LowerBound(static_cast<unsigned>(next)), released.end());
        a->WriteInt(next);
        gpg::RRef owner;
        a->Write(gpg::RTYPE_Of<BVIntSet>(), &released, &owner);
    }
};

void IDPOOL_RegisterReflection() {
    BVINTSET_RegisterReflection();
    static ThreadSafeCountedObjectTypeInfo countedType;
    static IdPoolTypeInfo poolType;
    static IdPoolSerializer serializer;
}

} // namespace Moho
