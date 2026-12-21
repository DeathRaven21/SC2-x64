#include "gpg/Bdf.h"
#include "gpg/Time.h"
#include "gpg/Zlib.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <memory>
#include <new>

namespace gpg {

void* BdfIO::Alloc(size_t n) { return ::operator new(n); }
void BdfIO::Free(void* p) { ::operator delete(p); }
void* BdfIO::AllocSection(unsigned, unsigned size) { return Alloc(size); }
void BdfIO::FreeSection(unsigned, void* p) { Free(p); }
void* BdfIO::Open(const char* name) { return std::fopen(name, "rb"); }
void BdfIO::Close(void* f) { std::fclose(static_cast<FILE*>(f)); }
bool BdfIO::Read(void* f, void* p, unsigned n) {
    return std::fread(p, 1, n, static_cast<FILE*>(f)) == n;
}

bool Bdf::Probe(const char* name) { // 0xb7be20
    auto* f = std::fopen(name, "rb");
    if (!f) return false;
    char tag[4];
    bool ok = std::fread(tag, 4, 1, f) == 1 &&
              (!std::memcmp(tag, "BDFM", 4) || !std::memcmp(tag, "MFDB", 4));
    std::fclose(f);
    return ok;
}
Bdf::Result Bdf::Check(const Header& h) { // 0xb7beb0
    if (!std::memcmp(h.tag, "BDFM", 4)) return ByteOrder;
    if (std::memcmp(h.tag, "MFDB", 4)) return NotBdf;
    return h.version == 7 ? Ok : Unsupported;
}
const char* Bdf::ErrorName(int error) { // 0xb7c6d0
    static const char* const messages[] = {
        "none", "other", "unsupported BDF version", "file is not BDF",
        "byte order does not match platform", "bad error code", "error during inflate",
        "not enough compressed data", "premature EOF", "too much compressed data",
        "bad compressed data", "failed to open file", "failed to read file",
        "invalid bdf header", "output buffer is too small"
    };
    return error >= 0 && error <= OutputTooSmall ? messages[error] : "bad error code";
}

Bdf::Bdf(const Bdf& other) // 0xb7c1d0
    : mIO(other.mIO), mCount(other.Count()), mFixups(other.mFixups) {
    if (!mCount) return;
    auto* p = mIO.Alloc(sizeof(Section) * mCount);
    if (!p) throw std::bad_alloc();
    mSections = new (p) Section[mCount]{};
    try {
        for (unsigned i = 0; i < mCount; ++i) {
            auto& s = mSections[i];
            s.size = other.Size(i);
            s.data = static_cast<uint8_t*>(mIO.AllocSection(i, s.size));
            if (!s.data) throw std::bad_alloc();
            std::memcpy(s.data, other.Data(i), s.size);
        }
    } catch (...) {
        Unload();
        throw;
    }
}

void Bdf::Unload() { // 0xb7c260, 0xb7c680
    if (!mSections) return;
    mFixups.clear();
    for (unsigned i = 0; i < mCount; ++i) {
        if (mSections[i].data) {
            mIO.FreeSection(i, mSections[i].data);
            mSections[i].data = nullptr;
        }
    }
    mIO.Free(mSections);
    mSections = nullptr; // original retains the previous count word
}

const uint8_t* Bdf::Resolve(unsigned i, unsigned pos) const {
    if (i >= mFixups.size()) return nullptr;
    const auto& row = mFixups[i];
    auto it = std::lower_bound(row.begin(), row.end(), pos,
                               [](const Fixup& a, unsigned v) { return a.offset < v; });
    return it != row.end() && it->offset == pos ? it->target : nullptr;
}

// 0xb7bf84 and 0xb7c0f0. Fixup *locations* count from the start of the
// output stream, but their *values* are relative to the individual section.
// Locations need not be sorted within a section (e.g. toc.win.bdf).
bool Bdf::Finalize(unsigned i, unsigned start, const uint32_t*& slot, const uint32_t* end) {
    const auto& s = mSections[i];
    auto& row = mFixups[i];
    while (slot < end && *slot < start + s.size) {
        unsigned pos = *slot++ - start;
        if (pos >= s.size || s.size - pos < 4) return false;
        uint32_t target;
        std::memcpy(&target, s.data + pos, sizeof target);
        if (target != UINT32_MAX && target > s.size) return false;
        row.push_back({pos, target == UINT32_MAX ? nullptr : s.data + target});
    }
    std::sort(row.begin(), row.end(), [](auto a, auto b) { return a.offset < b.offset; });
    return true;
}

Bdf::Result Bdf::Inflate(const Header& h, const uint32_t* table, uint8_t* input,
                         void* file, int64_t& ticks, unsigned& bytesRead) { // 0xb7bf00
    time::GetTicks();
    zlib::State z{};
    if (zlib::inflateInit2_(&z, 15, zlib::zlibVersion(), sizeof z)) return InflateFailed;
    struct Finish {
        zlib::State* z;
        ~Finish() { zlib::inflateEnd(z); }
    } finish{&z};
    unsigned left = h.compressedSize, start = 0, i = 0;
    const uint32_t* const end = table + h.fixupCount;
    uint8_t extra;
    bool trailer = false;
    for (;;) {
        if (z.availableOut == 0) {
            if (i) {
                if (!Finalize(i - 1, start, table, end)) return InvalidHeader;
                start += mSections[i - 1].size;
            }
            if (i == mCount) {
                // Avoid the old out-of-range allocation on an overlong stream
                // or a checksum split across the last two reads.
                trailer = true;
                z.out = &extra;
                z.availableOut = 1;
            } else {
                auto& s = mSections[i];
                s.data = static_cast<uint8_t*>(mIO.AllocSection(i, s.size));
                if (!s.data) return Other;
                z.out = s.data;
                z.availableOut = s.size;
                ++i;
            }
        }
        if (!z.availableIn) {
            if (!left) return Insufficient;
            unsigned n = std::min(left, 0x2000u);
            if (!mIO.Read(file, input, n)) return PrematureEof;
            bytesRead += n;
            left -= n;
            z.in = input;
            z.availableIn = n;
        }
        auto before = time::GetTicks();
        int status = zlib::inflate(&z, 0);
        ticks += time::GetTicks() - before;
        if (trailer && !z.availableOut) return Excess;
        switch (status) {
        case 0: break;
        case 1:
            if (!trailer && (z.availableOut || i != mCount)) return Insufficient;
            if (!trailer && !Finalize(i - 1, start, table, end)) return InvalidHeader;
            return table == end ? Ok : InvalidHeader;
        case -3: return BadData;
        case -5:
            if (!z.availableOut) return Excess;
            if (z.availableIn) return Insufficient;
            break;
        default: return InflateFailed;
        }
    }
}

Bdf::Result Bdf::Load(const char* name, int64_t& ticks, unsigned& bytesRead) { // 0xb7c270
    ticks = 0;
    bytesRead = 0;
    Unload();
    // 0xb7bdd0 / 0xb7be00. Buffers unwind in reverse order around the handle.
    auto free = [this](void* p) { mIO.Free(p); };
    auto close = [this](void* f) { mIO.Close(f); };
    using Buffer = std::unique_ptr<void, decltype(free)>;
    Buffer header(mIO.Alloc(sizeof(Header)), free);
    Buffer input(mIO.Alloc(0x2000), free);
    if (!header || !input) return Other;
    std::unique_ptr<void, decltype(close)> file(mIO.Open(name), close);
    if (!file) return OpenFailed;
    auto& h = *new (header.get()) Header;
    if (!mIO.Read(file.get(), &h, sizeof h)) return ReadFailed;
    if (Result code = Check(h)) return code;
    if (!h.sectionCount) return Ok;
    const uint64_t words = uint64_t(h.sectionCount) + h.fixupCount;
    if (words > (INT32_MAX - 31) / 4 || h.end > INT32_MAX) return InvalidHeader;
    const unsigned n = (unsigned(words) * 4 + 31) & ~31u;
    Buffer offsets(mIO.Alloc(n), free);
    if (!offsets) return Other;
    auto* table = new (offsets.get()) uint32_t[n / 4];
    if (!mIO.Read(file.get(), table, n)) return ReadFailed;
    auto* starts = table + h.fixupCount;
    for (unsigned i = 0; i < h.sectionCount; ++i)
        if (starts[i] > h.end || (i && starts[i] < starts[i-1])) return InvalidHeader;
    mCount = h.sectionCount;
    auto* storage = mIO.Alloc(sizeof(Section) * mCount);
    if (!storage) return Other;
    mSections = new (storage) Section[mCount]{};
    try {
        mFixups.resize(mCount);
        for (unsigned i = 0; i < mCount; ++i)
            mSections[i].size = (i + 1 == mCount ? h.end : starts[i+1]) - starts[i];
        Result result = Inflate(h, table, static_cast<uint8_t*>(input.get()), file.get(), ticks, bytesRead);
        if (result != Ok) Unload();
        return result;
    } catch (...) {
        Unload();
        throw;
    }
}

} // namespace gpg
