#pragma once
#include <cstddef>
#include <memory>

namespace gpg {

// Descriptive name for the single-pointer string at 0xb92960..0xb93660.
// A null buffer and a buffer whose first byte is zero are distinct.
class ByteString {
    std::unique_ptr<char[]> data_;
public:
    ByteString() = default;
    ByteString(ByteString&&) noexcept = default;
    ByteString& operator=(ByteString&&) noexcept = default;
    char* Data() { return data_.get(); }
    const char* Data() const { return data_.get(); }
    const char* Text() const { return data_ ? data_.get() : ""; }

    // A zero count requests the entire string. Inputs may point into this buffer.
    void Assign(const char*, std::size_t count = 0);
    char* Resize(std::size_t);
    void Append(const char*, std::size_t count = 0);
    void Insert(std::size_t pos, const char*, std::size_t count = 0);
    void Lower();
    void Format(const char*, ...);
    void AppendFormat(const char*, ...);
    static ByteString Formatted(const char*, ...);
    static ByteString Concat(const char*, const char*);
    static ByteString FromWide(const wchar_t*);
    static ByteString Substring(const char*, int start, int count);

    bool operator<(const ByteString&) const;
    static bool Equal(const char*, const char*);
    static bool StartsWithNoCase(const char* text, const char* prefix);
};

} // namespace gpg
