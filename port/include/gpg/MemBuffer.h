// gpg::MemBuffer<T>: a shared block of memory with a [begin, end) view into it.
// 32-bit layout: boost::shared_ptr<T> (pointer, count block), T* begin, T* end = 0x10 bytes. The port keeps the same
// members with std::shared_ptr.
#pragma once
#include <memory>

namespace gpg {

template <class T>
struct MemBuffer {
    std::shared_ptr<T> mData;
    T* mBegin = nullptr;
    T* mEnd = nullptr;

    MemBuffer() = default;
    MemBuffer(const std::shared_ptr<T>& data, T* begin, T* end) : mData(data), mBegin(begin), mEnd(end) {}
    // 0x442380-style conversion: a read-only view of a writable buffer
    template <class U> MemBuffer(const MemBuffer<U>& other) : mData(other.mData), mBegin(other.mBegin), mEnd(other.mEnd) {}
    size_t Size() const { return mBegin ? static_cast<size_t>(mEnd - mBegin) : 0; }
    // 0xb5b070 for char (ecx = this, stack = result, offset, length): a view of part of this buffer, sharing the
    // block. A part that runs past the end gives an empty view at null, which still shares the block.
    MemBuffer SubBuffer(unsigned offset, unsigned length) const {
        if (!mBegin || offset > Size() || length > Size() - offset)
            return MemBuffer(mData, nullptr, nullptr);
        return MemBuffer(mData, mBegin + offset, mBegin + offset + length);
    }
};

// 0xb5aa70 (ecx = size, stack = result): size zeroed bytes from the allocator, freed when the last owner lets go.
MemBuffer<char> AllocMemBuffer(unsigned size);
// 0xb5abb0 (ecx = size, stack = result, source): a new block holding a copy of size bytes; size 0 gives an empty
// buffer without a block.
MemBuffer<char> CopyMemBuffer(const void* source, unsigned size);
// 0xb5ad10 (ecx = &source, esi = result): a new block holding a copy of the buffer's view.
inline MemBuffer<char> CopyMemBuffer(const MemBuffer<char>& source) { return CopyMemBuffer(source.mBegin, static_cast<unsigned>(source.Size())); }

} // namespace gpg
