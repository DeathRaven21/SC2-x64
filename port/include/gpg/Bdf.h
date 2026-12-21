#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace gpg {

// 0xb7c270 uses the seven virtual methods below, in this order.
// Default implementations load a file without going through game archives.
class BdfIO {
public:
    virtual void* Alloc(size_t size);
    virtual void Free(void* memory);
    virtual void* AllocSection(unsigned index, unsigned size);
    virtual void FreeSection(unsigned index, void* memory);
    virtual void* Open(const char* name);
    virtual void Close(void* handle);
    virtual bool Read(void* handle, void* dest, unsigned count);
protected:
    ~BdfIO() = default;
};

class Bdf {
public:
    struct Header {
        char tag[4];
        uint32_t version, field8, fieldC;
        uint32_t compressedSize, end, fixupCount, sectionCount;
    };
    static_assert(sizeof(Header) == 32);
    enum Result {
        Ok = 0, Other, Unsupported, NotBdf, ByteOrder,
        InflateFailed = 6, Insufficient, PrematureEof, Excess, BadData,
        OpenFailed, ReadFailed, InvalidHeader, OutputTooSmall
    };

    explicit Bdf(BdfIO& io) : mIO(io) {} // 0xb7c1c0
    Bdf(const Bdf&);
    Bdf& operator=(const Bdf&) = delete;
    ~Bdf() { Unload(); }

    static bool Probe(const char* name);
    static const char* ErrorName(int error);
    static Result Check(const Header& header);
    Result Load(const char* name, int64_t& ticks, unsigned& bytesRead);
    void Unload();
    unsigned Count() const { return mSections ? mCount : 0; }
    unsigned Size(unsigned i) const { return mSections[i].size; } // 0xb7bd30
    const uint8_t* Data(unsigned i) const { return mSections[i].data; }

    // Each serialized pointer is a 4-byte slot. Data keeps the packed representation.
    // Resolve looks up the full-width address for a slot offset within a section.
    // As in 0xb7c1d0 a copy's pointer slots alias the source's target storage.
    // Keep the original loaded while using those results.
    const uint8_t* Resolve(unsigned section, unsigned offset) const;
private:
    struct Section { unsigned size; uint8_t* data; };
    struct Fixup { unsigned offset; const uint8_t* target; };
    BdfIO& mIO;
    unsigned mCount = 0;
    Section* mSections = nullptr;
    std::vector<std::vector<Fixup>> mFixups;
    Result Inflate(const Header& header, const uint32_t* table, uint8_t* input,
                   void* file, int64_t& ticks, unsigned& bytesRead);
    bool Finalize(unsigned i, unsigned start, const uint32_t*& slot, const uint32_t* end);
};
} // namespace gpg
