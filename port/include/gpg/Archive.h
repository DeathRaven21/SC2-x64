// gpg serialization archives: literal 64-bit port of exe 0xb66120 .. 0xb67190 (SerHelperBase, ReadArchive,
// WriteArchive) and 0xb5b330 .. 0xb5bc70 (the binary archives over a C FILE). Class names come from the exe's RTTI;
// member and method names are descriptive. Each comment gives the original address and argument passing.
//
// Format, as the archives produce it: a value is written raw; an object is "{" type-handle fields "}"; a pointer is
// "0" (null), "*" index (an object already written) or "N" type-handle [constructor arguments] fields "}".
// A type handle is the index of a type already named in this archive, or -1 name version for a new one.
#pragma once
#include "gpg/RType.h"
#include "gpg/DListNode.h"
#include <cstdio>
#include <iosfwd>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace gpg {

enum ArchiveToken { kTokenEnd = 0, kTokenNewObject = 1, kTokenNull = 2, kTokenExisting = 3, kTokenObject = 4 };
// Who frees an object that was read or written through a pointer.
enum TrackedState { kTrackReserved = 0, kTrackUnowned = 1, kTrackOwned = 2, kTrackShared = 3 };

// What a type's mSerSaveConstructArgs reports back: {+0 state, +4 whether the fields still have to be saved}.
struct SerSaveConstructResult {
    int mState = 0;
    bool mSaveFields = true;
};
// One pointer a ReadArchive has met: 0x14 bytes in the original, and what a type's mSerLoadConstruct fills in
// (there followed by one byte: whether the fields still have to be loaded).
struct TrackedPointerInfo {
    void* mObj = nullptr;                // +0
    RType* mType = nullptr;              // +4
    std::shared_ptr<void> mShared;       // +8
    int mState = kTrackReserved;         // +0x10
};
struct SerConstructResult : TrackedPointerInfo {
    bool mLoadFields = true;             // +0x14
    // 0xb66a50 / 0xb66a30 / 0xb66a70 (eax = this, ecx = &ref, stack = flags): bit 0 of flags: the fields are done.
    void SetUnowned(const RRef& ref, unsigned flags) { mObj = ref.mObj; mType = ref.mType; mState = kTrackUnowned; if (flags & 1) mLoadFields = false; }
    void SetOwned(const RRef& ref, unsigned flags) { mObj = ref.mObj; mType = ref.mType; mState = kTrackOwned; if (flags & 1) mLoadFields = false; }
    void SetShared(const RRef& ref, unsigned flags) { mObj = ref.mObj; mType = ref.mType; mState = kTrackShared; if (flags & 1) mLoadFields = false; }
    // 0xb66a90 (esi = this, stack = &shared, type): a shared object, fields done.
    void SetShared(const std::shared_ptr<void>& shared, RType* type) { mShared = shared; mObj = shared.get(); mType = type; mState = kTrackShared; mLoadFields = false; }
};

// Base of the objects that install serializer functions into types (vtable 0x13a65f8). Every helper links itself
// into one global list when constructed; the first archive that is constructed runs them all.
class SerHelperBase : private DListNode {
    friend void SER_RunHelpers();
public:
    SerHelperBase(const SerHelperBase&) = delete;
    SerHelperBase& operator=(const SerHelperBase&) = delete;
    ~SerHelperBase() { Unlink(); }        // 0x4011a0, 0x401eb0
    SerHelperBase();                     // 0xb66120
    virtual void Init() = 0;             // slot 0
};
// 0xb661b0: runs Init of every helper constructed so far, oldest first, and empties the list.
void SER_RunHelpers();

// 0xb703d0 / 0xb70430 and the corresponding task serializers.
template <class T> struct SerSaveLoadHelper : SerHelperBase {
    typedef void (*LoadFn)(ReadArchive*, void*, int, RRef*);
    typedef void (*SaveFn)(WriteArchive*, void*, int, RRef*);
    SerSaveLoadHelper(LoadFn load, SaveFn save) : mLoad(load), mSave(save) {}
    void Init() override {
        RType* type = RTYPE_Of<T>();
        type->mSerLoad = mLoad;
        type->mSerSave = mSave;
    }
    LoadFn mLoad;        // +0xc
    SaveFn mSave;        // +0x10
};

// 0x4097f0, 0x4bc090, 0x4bc0c0
template <class T> struct SerConstructHelper : SerHelperBase {
    typedef void (*ConstructFn)(ReadArchive*, int, RRef*, SerConstructResult*);
    typedef void (*DeleteFn)(void*);
    SerConstructHelper(ConstructFn construct, DeleteFn del) : mConstruct(construct), mDelete(del) {}
    void Init() override {
        RType* type = RTYPE_Of<T>();
        type->mSerLoadConstruct = mConstruct;
        type->mFuncs[2] = reinterpret_cast<void*>(mDelete);
    }
    ConstructFn mConstruct;   // +0xc
    DeleteFn mDelete;         // +0x10
};

// 0x4bc030, 0x4bc060. Produces the constructor data before the fields.
template <class T> struct SerSaveConstructHelper : SerHelperBase {
    typedef void (*SaveFn)(WriteArchive*, void*, int, RRef*, SerSaveConstructResult*);
    explicit SerSaveConstructHelper(SaveFn fn) : mSave(fn) {}
    void Init() override { RTYPE_Of<T>()->mSerSaveConstructArgs = mSave; }
    SaveFn mSave;             // +0xc
};

class ReadArchive {                      // vtable 0x13a65ac, 0x38 bytes in the original
public:
    ReadArchive();                                       // 0xb66260
    virtual ~ReadArchive();                              // slot 0: 0xb662d0 / 0xb662f0
    virtual bool Unknown1() { return true; }             // slot 1: 0xb5b330
    virtual void ReadBytes(char* data, unsigned size) = 0;   // slot 2
    virtual void ReadString(std::string* out) = 0;       // slot 3
    virtual void ReadFloat(float* out) = 0;              // slot 4 (4 bytes)
    virtual void ReadUInt64(unsigned long long* out) = 0;    // slot 5 (8)
    virtual void ReadInt64(long long* out) = 0;          // slot 6 (8)
    virtual void ReadULong(unsigned long* out) = 0;      // slot 7 (4)
    virtual void ReadLong(long* out) = 0;                // slot 8 (4)
    virtual void ReadUInt(unsigned* out) = 0;            // slot 9 (4)
    virtual void ReadInt(int* out) = 0;                  // slot 10 (4)
    virtual void ReadUShort(unsigned short* out) = 0;    // slot 11 (2)
    virtual void ReadShort(short* out) = 0;              // slot 12 (2)
    virtual void ReadUChar(unsigned char* out) = 0;      // slot 13 (1)
    virtual void ReadChar(char* out) = 0;                // slot 14 (1)
    virtual void ReadBool(bool* out) = 0;                // slot 15 (1)
    // slot 16: 0xb66970. Called with true wherever the stream is not what was expected, and by the destructor:
    // deletes the objects the archive created that nobody took (state unowned) and forgets all types and pointers.
    virtual void Reset(bool unused);
    virtual int NextToken() = 0;                         // slot 17

    struct TypeHandle { RType* mType; int mVersion; };
    // 0xb663e0 (stack = this, result)
    TypeHandle ReadTypeHandle();
    // 0xb66560 (eax = type, esi = this, stack = object, owner): reads an object in place, or a pointer for types
    // whose IsPointer gives an interface.
    void Read(RType* type, void* object, RRef* owner);
    // 0xb66610 (stack = this, owner): reads a pointer; the result stays inside the archive.
    TrackedPointerInfo* ReadPointer(RRef* owner);
    // 0xb668c0 (edi = this, stack = &ref): tells the archive about an object that exists already (the counterpart
    // of WriteArchive::PreRegisterOwned), so that later pointers to it resolve.
    ReadArchive* PreRegister(const RRef& ref);

    std::vector<TypeHandle> mTypes;                      // +4
    std::vector<TrackedPointerInfo> mPointers;           // +0x14
    TrackedPointerInfo mNull;                            // +0x24
};

class WriteArchive {                     // vtable 0x13a655c, 0x20 bytes in the original
public:
    WriteArchive();                                      // 0xb66b10
    virtual ~WriteArchive();                             // slot 0: 0xb66ba0 / 0xb66c20
    virtual void WriteBytes(const char* data, unsigned size) = 0;   // slot 1
    virtual void WriteString(const std::string& text) = 0;   // slot 2
    virtual void WriteFloat(float v) = 0;                // slot 3 (4 bytes)
    virtual void WriteUInt64(unsigned long long v) = 0;  // slot 4 (8)
    virtual void WriteInt64(long long v) = 0;            // slot 5 (8)
    virtual void WriteULong(unsigned long v) = 0;        // slot 6 (4)
    virtual void WriteLong(long v) = 0;                  // slot 7 (4)
    virtual void WriteUInt(unsigned v) = 0;              // slot 8 (4)
    virtual void WriteInt(int v) = 0;                    // slot 9 (4)
    virtual void WriteUShort(unsigned short v) = 0;      // slot 10 (2)
    virtual void WriteShort(short v) = 0;                // slot 11 (2)
    virtual void WriteUChar(unsigned char v) = 0;        // slot 12 (1)
    virtual void WriteChar(char v) = 0;                  // slot 13 (1)
    virtual void WriteBool(bool v) = 0;                  // slot 14 (1)
    // slot 15: 0xb670d0. Forgets all types and pointers. With error false it first checks that every object written
    // through a pointer got an owner, and calls itself with true if one did not.
    virtual void Reset(bool error);
    virtual void Close();                                // slot 16: 0xb67180 = Reset(false)
    virtual void WriteToken(int token) = 0;              // slot 17

    // 0xb66cd0 (ecx = this, stack = type)
    void WriteTypeHandle(RType* type);
    // 0xb66df0 (eax = this, esi = type, stack = object, owner)
    void Write(RType* type, void* object, RRef* owner);
    // 0xb66e90 (edi = this, stack = &ref, kind, owner): kind is a TrackedState: unowned, owned or shared.
    void WritePointer(const RRef& ref, int kind, RRef* owner);
    // 0xb67050 (eax = &ref, edi = this): an object that is written by value elsewhere and owned already.
    WriteArchive* PreRegisterOwned(const RRef& ref);

    struct RefLess {                                     // 0xb66af0: by type, then by object
        bool operator()(const RRef& a, const RRef& b) const {
            if (a.mType != b.mType) return reinterpret_cast<uintptr_t>(a.mType) < reinterpret_cast<uintptr_t>(b.mType);
            return reinterpret_cast<uintptr_t>(a.mObj) < reinterpret_cast<uintptr_t>(b.mObj);
        }
    };
    std::map<const RType*, int> mTypes;                  // +4
    std::map<RRef, unsigned, RefLess> mPointers;         // +0x10: index in the low 30 bits, TrackedState in the top 2
    unsigned mResets = 0;                                // not in the original: counts Reset calls (see WritePointer)
};

class BinaryReadArchive : public ReadArchive {           // vtable 0x13a5dfc
public:
    explicit BinaryReadArchive(const std::shared_ptr<FILE>& file);   // 0xb5b340 (esi = this, edi = &file)
    void ReadBytes(char* data, unsigned size) override;  // 0xb5b380
    void ReadString(std::string* out) override;          // 0xb5b6c0
    void ReadFloat(float* out) override;                 // 0xb5b680
    void ReadUInt64(unsigned long long* out) override;   // 0xb5b640
    void ReadInt64(long long* out) override;             // 0xb5b600
    void ReadULong(unsigned long* out) override;         // 0xb5b5c0
    void ReadLong(long* out) override;                   // 0xb5b580
    void ReadUInt(unsigned* out) override;               // 0xb5b540
    void ReadInt(int* out) override;                     // 0xb5b500
    void ReadUShort(unsigned short* out) override;       // 0xb5b4c0
    void ReadShort(short* out) override;                 // 0xb5b480
    void ReadUChar(unsigned char* out) override;         // 0xb5b440
    void ReadChar(char* out) override;                   // 0xb5b400
    void ReadBool(bool* out) override;                   // 0xb5b3c0
    int NextToken() override;                            // 0xb5b750
private:
    void Raw(void* data, unsigned size);
    std::shared_ptr<FILE> mFile;                         // +0x38
    FILE* mStream;                                       // +0x40
};

class BinaryWriteArchive : public WriteArchive {         // vtable 0x13a5e4c
public:
    explicit BinaryWriteArchive(const std::shared_ptr<FILE>& file);
    void WriteBytes(const char* data, unsigned size) override;   // 0xb5b9b0
    void WriteString(const std::string& text) override;  // 0xb5bb50
    void WriteFloat(float v) override;                   // 0xb5bb30
    void WriteUInt64(unsigned long long v) override;     // 0xb5bb10
    void WriteInt64(long long v) override;               // 0xb5baf0
    void WriteULong(unsigned long v) override;           // 0xb5bad0
    void WriteLong(long v) override;                     // 0xb5bab0
    void WriteUInt(unsigned v) override;                 // 0xb5ba90
    void WriteInt(int v) override;                       // 0xb5ba70
    void WriteUShort(unsigned short v) override;         // 0xb5ba50
    void WriteShort(short v) override;                   // 0xb5ba30
    void WriteUChar(unsigned char v) override;           // 0xb5ba10
    void WriteChar(char v) override;                     // 0xb5b9f0
    void WriteBool(bool v) override;                     // 0xb5b9d0
    void WriteToken(int token) override;                 // 0xb5bba0
private:
    std::shared_ptr<FILE> mFile;                         // +0x20
    FILE* mStream;                                       // +0x28
};

// Text archives over C++ streams (0xb6aa40 .. 0xb6b760). Every value is followed by a space; strings are quoted
// with \n \t \" \\ and \ooo escapes and end the line; raw bytes are two hex digits each, 32 to a line.
// NOT compared with the original (that needs the original's iostreams running inside the test loader).
// Known differences: number parsing is this C++ library's, not the 2008 one's (out-of-range and malformed
// numbers may be treated differently); NaN text is approximated ("1.#QNAN" / "-1.#IND").
class TextReadArchive : public ReadArchive {             // vtable 0x13a669c
public:
    // 0xb6aa40 (stack = this, edi = &stream): also makes the stream throw on failed reads (failbit | badbit).
    explicit TextReadArchive(const std::shared_ptr<std::istream>& stream);
    void ReadBytes(char* data, unsigned size) override;  // 0xb6aac0
    void ReadString(std::string* out) override;          // 0xb6adc0
    void ReadFloat(float* out) override;                 // 0xb6acd0
    void ReadUInt64(unsigned long long* out) override;   // 0xb6acb0
    void ReadInt64(long long* out) override;             // 0xb6ac90
    void ReadULong(unsigned long* out) override;         // 0xb6ac70
    void ReadLong(long* out) override;                   // 0xb6ac50
    void ReadUInt(unsigned* out) override;               // 0xb6ac30
    void ReadInt(int* out) override;                     // 0xb6ac10
    void ReadUShort(unsigned short* out) override;       // 0xb6abf0
    void ReadShort(short* out) override;                 // 0xb6abd0
    void ReadUChar(unsigned char* out) override;         // 0xb6abb0
    void ReadChar(char* out) override;                   // 0xb6ab90
    void ReadBool(bool* out) override;                   // 0xb6ab70
    int NextToken() override;                            // 0xb6aef0
private:
    std::shared_ptr<std::istream> mHold;                 // +0x38
    std::istream* mStream;                               // +0x40
};

class TextWriteArchive : public WriteArchive {           // vtable 0x13a66ec
public:
    explicit TextWriteArchive(const std::shared_ptr<std::ostream>& stream);   // 0xb6b0d0 (esi = this, edi = &stream)
    void WriteBytes(const char* data, unsigned size) override;   // 0xb6b100
    void WriteString(const std::string& text) override;  // 0xb6b450
    void WriteFloat(float v) override;                   // 0xb6b420
    void WriteUInt64(unsigned long long v) override;     // 0xb6b3f0
    void WriteInt64(long long v) override;               // 0xb6b3c0
    void WriteULong(unsigned long v) override;           // 0xb6b390
    void WriteLong(long v) override;                     // 0xb6b360
    void WriteUInt(unsigned v) override;                 // 0xb6b330
    void WriteInt(int v) override;                       // 0xb6b300
    void WriteUShort(unsigned short v) override;         // 0xb6b2d0
    void WriteShort(short v) override;                   // 0xb6b2a0
    void WriteUChar(unsigned char v) override;           // 0xb6b270
    void WriteChar(char v) override;                     // 0xb6b240
    void WriteBool(bool v) override;                     // 0xb6b210
    void WriteToken(int token) override;                 // 0xb6b5d0
private:
    std::shared_ptr<std::ostream> mHold;                 // +0x20
    std::ostream* mStream;                               // +0x28
};

} // namespace gpg
