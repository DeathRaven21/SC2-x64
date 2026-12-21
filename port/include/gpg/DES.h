#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>

namespace gpg {

// Legacy DESImpl<0> decoder for existing engine data. In chained mode the
// first eight input bytes are the IV. Only complete blocks are processed.
class DESImpl {
public:
    using Block=std::array<std::uint8_t,8>;
    DESImpl() = default;                                                      // 0x434a00
    DESImpl(const DESImpl&)=delete;
    DESImpl& operator=(const DESImpl&)=delete;
    virtual ~DESImpl() = default;                                         // 0x434a30, 0x434b30

    bool Decode(const std::uint8_t* data,std::size_t length);              // 0x435a00
    const std::uint8_t* Data() const { return mData; }
    std::size_t Size() const { return mSize; }
    std::size_t Capacity() const { return mCapacity; }
    void SetBuffer(std::uint8_t* buffer,std::size_t capacity);

    Block key1{},key2{};
    bool padding=true, chaining=true;
    unsigned passes=3;

private:
    std::unique_ptr<std::uint8_t[]> mOwned;
    std::uint8_t* mData=nullptr;
    std::size_t mCapacity=0,mSize=0;
    bool mExternal=false;
};

} // namespace gpg
