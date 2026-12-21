// gpg serialization archives: literal 64-bit port. See include/gpg/Archive.h.
#include "gpg/Archive.h"
#include <cstring>

namespace gpg {

// ---------------------------------------------------------------------------------------------------------------
// SerHelperBase

namespace {
// 0x18ca77c. The native sentinel is valid even when the ring is empty.
DListNode& HelperList() {
    static DListNode head;
    return head;
}
} // namespace

SerHelperBase::SerHelperBase() { MoveToTailOf(&HelperList()); } // 0xb66120

void SER_RunHelpers() { // 0xb661b0
    auto& head = HelperList();
    while (!head.Empty()) {
        // Init may queue another helper, or destroy one still waiting.
        auto* helper = static_cast<SerHelperBase*>(head.mNext);
        helper->Unlink();
        helper->Init();
    }
}

// ---------------------------------------------------------------------------------------------------------------
// ReadArchive

ReadArchive::ReadArchive() { SER_RunHelpers(); }

ReadArchive::~ReadArchive() { ReadArchive::Reset(true); }

void ReadArchive::Reset(bool) {
    for (size_t i = 0; i < mPointers.size(); i++) {
        TrackedPointerInfo& p = mPointers[i];
        if (p.mState == kTrackUnowned) RRef{p.mObj,p.mType}.Delete();
    }
    mTypes.clear();
    mPointers.clear();
}

ReadArchive::TypeHandle ReadArchive::ReadTypeHandle() {
    TypeHandle none = {nullptr, 0};
    // When the read fails the original is left with what its stack slot held: a stack address, which is never -1
    // and never a valid index, so it takes the error path below. The same is arranged here.
    int index = 0x7fffffff;
    ReadInt(&index);
    if (index == -1) {
        std::string name;
        ReadString(&name);
        RType* type = RTYPE_FindNamed(name.c_str());
        if (!type) {
            Reset(true);
            return none;
        }
        int version;
        ReadInt(&version);
        TypeHandle handle = {type, version};
        mTypes.push_back(handle);
        return handle;
    }
    if (index >= 0 && index < static_cast<int>(mTypes.size())) return mTypes[static_cast<size_t>(index)];
    Reset(true);
    return none;
}

void ReadArchive::Read(RType* type, void* object, RRef* owner) {
    if (!type->mSerLoad) {
        const RIndexed* pointer = type->IsPointer();
        if (pointer) {
            pointer->AssignPointer(object, ReadPointer(owner));
            return;
        }
    } else if (NextToken() == kTokenObject) {
        TypeHandle handle = ReadTypeHandle();
        if (type != handle.mType) {
            Reset(true);
            return;
        }
        type->mSerLoad(this, object, handle.mVersion, owner);
        if (NextToken() == kTokenEnd) return;
    }
    Reset(true);
}

TrackedPointerInfo* ReadArchive::ReadPointer(RRef* owner) {
    int token = NextToken();
    if (token != kTokenNewObject) {
        if (token != kTokenNull) {
            if (token == kTokenExisting) {
                // When the read fails the original is left with the low 32 bits of owner (its stack slot is
                // reused): 0 for the usual null owner.
                int index = static_cast<int>(reinterpret_cast<uintptr_t>(owner));
                ReadInt(&index);
                if (index >= 0 && index < static_cast<int>(mPointers.size()) && mPointers[static_cast<size_t>(index)].mState != kTrackReserved)
                    return &mPointers[static_cast<size_t>(index)];
            }
            Reset(true);
        }
        return &mNull;
    }
    size_t index = mPointers.size();
    mPointers.push_back(TrackedPointerInfo());
    TypeHandle handle = ReadTypeHandle();
    RType* type = handle.mType;
    if (!type || index >= mPointers.size()) return &mNull;
    SerConstructResult made;
    if (type->mSerLoadConstruct) {
        type->mSerLoadConstruct(this, handle.mVersion, owner, &made);
    } else {
        RRef ref = type->NewRef();
        made.mObj = ref.mObj;
        made.mType = ref.mType;
        made.mState = kTrackUnowned;
    }
    // 0xb66870 copies the entry after construction. A failed nested read
    // may already have cleared the reservation through Reset.
    if (index >= mPointers.size() || mPointers[index].mState != kTrackReserved) {
        if (made.mState == kTrackUnowned && made.mObj) RRef{made.mObj,made.mType}.Delete();
        return &mNull;
    }
    mPointers[index] = made;
    if (made.mLoadFields) {
        if (!type->mSerLoad) {
            Reset(true);
            return &mNull;
        }
        type->mSerLoad(this, made.mObj, handle.mVersion, owner);
        if (index >= mPointers.size()) return &mNull;
    }
    if (NextToken() != kTokenEnd) {
        Reset(true);
        return &mNull;
    }
    return index < mPointers.size() ? &mPointers[index] : &mNull;
}

ReadArchive* ReadArchive::PreRegister(const RRef& ref) {
    TrackedPointerInfo p;
    p.mObj = ref.mObj;
    p.mType = ref.mType;
    p.mState = kTrackOwned;
    mPointers.push_back(p);
    return this;
}

// ---------------------------------------------------------------------------------------------------------------
// WriteArchive

WriteArchive::WriteArchive() { SER_RunHelpers(); }

WriteArchive::~WriteArchive() { WriteArchive::Reset(true); }

void WriteArchive::Reset(bool error) {
    if (!error) {
        for (std::map<RRef, unsigned, RefLess>::iterator it = mPointers.begin(); it != mPointers.end(); ++it) {
            if ((it->second & 0xc0000000u) == 0x40000000u) {
                Reset(true);                     // through the virtual table in the original too
                return;
            }
        }
    }
    mTypes.clear();
    mPointers.clear();
    mResets++;
}

void WriteArchive::Close() { Reset(false); }

void WriteArchive::WriteTypeHandle(RType* type) {
    std::map<const RType*, int>::iterator it = mTypes.find(type);
    if (it != mTypes.end()) {
        WriteInt(it->second);
        return;
    }
    WriteInt(-1);
    const char* name = type->GetName();
    WriteString(std::string(name, strlen(name)));
    WriteInt(type->mVersion);
    int index = static_cast<int>(mTypes.size());
    mTypes[type] = index;
}

void WriteArchive::Write(RType* type, void* object, RRef* owner) {
    if (type->mSerSave) {
        WriteToken(kTokenObject);
        WriteTypeHandle(type);
        type->mSerSave(this, object, type->mVersion, owner);
        WriteToken(kTokenEnd);
        return;
    }
    const RIndexed* pointer = type->IsPointer();
    if (!pointer) {
        Reset(true);
        return;
    }
    WritePointer(pointer->SubscriptIndex(object, 0), kTrackUnowned, owner);
}

void WriteArchive::WritePointer(const RRef& ref, int kind, RRef* owner) {
    if (!ref.mObj) {
        WriteToken(kTokenNull);
        return;
    }
    // The original keeps a pointer to the object's map entry across the type's callbacks. A callback that runs
    // into an error makes the archive forget everything (Reset), and the original then goes on reading and writing
    // the freed entry. The port keeps the entry's value in `stale` for that case: the same result as the original
    // as long as the freed memory is not reused in between (when it is, the original's result depends on its
    // memory allocator; the test does not cover errors inside nested writes for that reason).
    unsigned stale = 0;
    unsigned* info;
    std::map<RRef, unsigned, RefLess>::iterator it = mPointers.find(ref);
    if (it == mPointers.end()) {
        unsigned index = static_cast<unsigned>(mPointers.size()) & 0x3fffffffu;
        info = &mPointers.insert(std::make_pair(ref, index)).first->second;
        unsigned generation = mResets;
        WriteToken(kTokenNewObject);
        RType* type = ref.mType;
        if (!type->mSerLoadConstruct && !type->mFuncs[0]) {
            Reset(true);
            return;
        }
        WriteTypeHandle(type);
        SerSaveConstructResult result;
        int state;
        if (type->mSerSaveConstructArgs) {
            type->mSerSaveConstructArgs(this, ref.mObj, type->mVersion, owner, &result);
            state = result.mState;
        } else {
            state = kTrackUnowned;
        }
        if (generation != mResets) { stale = index; info = &stale; generation = mResets; }
        *info = (*info & 0x3fffffffu) | (static_cast<unsigned>(state) << 30);
        if (result.mSaveFields) {
            if (!type->mSerSave) {
                Reset(true);
                return;
            }
            type->mSerSave(this, ref.mObj, type->mVersion, owner);
            if (generation != mResets && info != &stale) { stale = (index & 0x3fffffffu) | (static_cast<unsigned>(state) << 30); info = &stale; }
        }
        WriteToken(kTokenEnd);
    } else {
        info = &it->second;
        if ((*info & 0xc0000000u) == 0) {        // still being written: a pointer cycle through constructor arguments
            Reset(true);
            return;
        }
        WriteToken(kTokenExisting);
        WriteInt(static_cast<int>(*info << 2) >> 2);
    }
    if (kind == kTrackOwned) {
        if ((*info & 0xc0000000u) == 0x40000000u) {
            *info = (*info & 0x3fffffffu) | 0x80000000u;
            return;
        }
        Reset(true);                             // owned twice, or owned after shared
    } else if (kind == kTrackShared) {
        // The original compares the sign-extended state with 2, which no state gives (owned is -2 there), so a
        // shared pointer to an owned object is accepted.
        if ((static_cast<int>(*info) >> 30) == 2) {
            Reset(true);
            return;
        }
        *info |= 0xc0000000u;
    }
}
WriteArchive* WriteArchive::PreRegisterOwned(const RRef& ref) {
    if (!ref.mObj || mPointers.find(ref) != mPointers.end()) {
        Reset(true);
        return this;
    }
    unsigned index = static_cast<unsigned>(mPointers.size()) & 0x3fffffffu;
    mPointers.insert(std::make_pair(ref, index | 0x80000000u));
    return this;
}

// ---------------------------------------------------------------------------------------------------------------
// Binary archives

BinaryReadArchive::BinaryReadArchive(const std::shared_ptr<FILE>& file) : mFile(file), mStream(file.get()) {}

// Every read is one fread of one item; after a short read the original asks feof and ferror and ignores both.
void BinaryReadArchive::Raw(void* data, unsigned size) {
    if (fread(data, size, 1, mStream) != 1) { feof(mStream); ferror(mStream); }
}
void BinaryReadArchive::ReadBytes(char* data, unsigned size) { Raw(data, size); }
void BinaryReadArchive::ReadFloat(float* out) { Raw(out, 4); }
void BinaryReadArchive::ReadUInt64(unsigned long long* out) { Raw(out, 8); }
void BinaryReadArchive::ReadInt64(long long* out) { Raw(out, 8); }
void BinaryReadArchive::ReadULong(unsigned long* out) { Raw(out, 4); }
void BinaryReadArchive::ReadLong(long* out) { Raw(out, 4); }
void BinaryReadArchive::ReadUInt(unsigned* out) { Raw(out, 4); }
void BinaryReadArchive::ReadInt(int* out) { Raw(out, 4); }
void BinaryReadArchive::ReadUShort(unsigned short* out) { Raw(out, 2); }
void BinaryReadArchive::ReadShort(short* out) { Raw(out, 2); }
void BinaryReadArchive::ReadUChar(unsigned char* out) { Raw(out, 1); }
void BinaryReadArchive::ReadChar(char* out) { Raw(out, 1); }
void BinaryReadArchive::ReadBool(bool* out) { Raw(out, 1); }

void BinaryReadArchive::ReadString(std::string* out) {
    // When the read fails the original is left with the low 32 bits of its own address as the length (and then
    // tries to read that many bytes). That cannot be reproduced; the port reads nothing in that case.
    unsigned length = 0;
    Raw(&length, 4);
    out->resize(length);
    if (length) ReadBytes(&(*out)[0], length);
}

int BinaryReadArchive::NextToken() {
    // When the read fails the original switches on the top byte of its own address, which for ordinary addresses
    // is none of the token characters: the end token.
    char c = 0;
    Raw(&c, 1);
    switch (c) {
    case 'N': return kTokenNewObject;
    case '0': return kTokenNull;
    case '*': return kTokenExisting;
    case '{': return kTokenObject;
    default: return kTokenEnd;                   // '}' and everything else
    }
}

BinaryWriteArchive::BinaryWriteArchive(const std::shared_ptr<FILE>& file) : mFile(file), mStream(file.get()) {}

void BinaryWriteArchive::WriteBytes(const char* data, unsigned size) { fwrite(data, size, 1, mStream); }
void BinaryWriteArchive::WriteFloat(float v) { fwrite(&v, 4, 1, mStream); }
void BinaryWriteArchive::WriteUInt64(unsigned long long v) { fwrite(&v, 8, 1, mStream); }
void BinaryWriteArchive::WriteInt64(long long v) { fwrite(&v, 8, 1, mStream); }
void BinaryWriteArchive::WriteULong(unsigned long v) { fwrite(&v, 4, 1, mStream); }
void BinaryWriteArchive::WriteLong(long v) { fwrite(&v, 4, 1, mStream); }
void BinaryWriteArchive::WriteUInt(unsigned v) { fwrite(&v, 4, 1, mStream); }
void BinaryWriteArchive::WriteInt(int v) { fwrite(&v, 4, 1, mStream); }
void BinaryWriteArchive::WriteUShort(unsigned short v) { fwrite(&v, 2, 1, mStream); }
void BinaryWriteArchive::WriteShort(short v) { fwrite(&v, 2, 1, mStream); }
void BinaryWriteArchive::WriteUChar(unsigned char v) { fwrite(&v, 1, 1, mStream); }
void BinaryWriteArchive::WriteChar(char v) { fwrite(&v, 1, 1, mStream); }
void BinaryWriteArchive::WriteBool(bool v) { fwrite(&v, 1, 1, mStream); }

void BinaryWriteArchive::WriteString(const std::string& text) {
    unsigned length = static_cast<unsigned>(text.size());
    fwrite(&length, 4, 1, mStream);
    if (length) fwrite(text.data(), length, 1, mStream);
}

void BinaryWriteArchive::WriteToken(int token) {
    static const char kChars[] = "}N0*{";        // 0x13a5dec
    char c = kChars[token];
    fwrite(&c, 1, 1, mStream);
}

} // namespace gpg
