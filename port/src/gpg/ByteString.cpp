#include "gpg/ByteString.h"
#include "gpg/Str.h"
#include <algorithm>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <new>

namespace gpg {
namespace {
using Buffer = std::unique_ptr<char[]>;
Buffer Allocate(std::size_t len, std::size_t extra = 0) {
    if (SIZE_MAX - len <= extra) throw std::bad_array_new_length();
    Buffer out(new char[len + extra + 1]);
    out[len + extra] = 0;
    return out;
}
char Upper(char c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
} // namespace

// 0xb92960 (edi=this, eax=count)
void ByteString::Assign(const char* s, std::size_t count) {
    if (!s || !*s) { data_.reset(); return; }
    if (!count) count = std::strlen(s);
    auto fresh = Allocate(count);
    std::memcpy(fresh.get(), s, count);
    data_ = std::move(fresh);
}

// 0xb929e0 (esi=size). A fresh buffer has only its last byte initialized.
char* ByteString::Resize(std::size_t size) {
    auto fresh = Allocate(size);
    if (data_) {
        const auto n = std::min(size, std::strlen(Data()));
        std::memcpy(fresh.get(), Data(), n);
        fresh[n] = 0;
    }
    data_ = std::move(fresh);
    return Data();
}

// 0xb92b80. When the destination is null SC2 copies count+1 from the source.
// Explicitly terminate here since the caller may only have count bytes.
void ByteString::Append(const char* s, std::size_t count) {
    if (!s || !*s) return;
    if (!count) count = std::strlen(s);
    const auto n = std::strlen(Text());
    auto fresh = Allocate(n, count);
    if (n) std::memcpy(fresh.get(), Data(), n);
    std::memcpy(fresh.get() + n, s, count);
    data_ = std::move(fresh);
}

// 0xb92c90 (eax=count)
void ByteString::Insert(std::size_t pos, const char* s, std::size_t count) {
    if (!s) return;
    if (!count) count = std::strlen(s);
    if (!count) return;
    const auto n = std::strlen(Text());
    if (pos > n) return;
    auto fresh = Allocate(n, count);
    if (pos) std::memcpy(fresh.get(), Data(), pos);
    std::memcpy(fresh.get() + pos, s, count);
    if (pos < n) std::memcpy(fresh.get() + pos + count, Data() + pos, n - pos);
    data_ = std::move(fresh);
}

// 0xb92ae0, 0xb92b30, 0xb930e0. Keep a guard NUL outside SC2's 4096-byte buffer
// so a negative CRT truncation result cannot turn into an enormous copy.
static int Print(char (&buf)[4097], const char* fmt, va_list args) {
    const int n = _vsnprintf(buf, 4096, fmt, args);
    return n < 0 || n > 4096 ? 0 : n;
}
void ByteString::Format(const char* fmt, ...) {
    char buf[4097]{};
    va_list args;
    va_start(args, fmt);
    const int n = Print(buf, fmt, args);
    va_end(args);
    Assign(buf, n);
}
void ByteString::AppendFormat(const char* fmt, ...) {
    char buf[4097]{};
    va_list args;
    va_start(args, fmt);
    const int n = Print(buf, fmt, args);
    va_end(args);
    Append(buf, n);
}
ByteString ByteString::Formatted(const char* fmt, ...) {
    char buf[4097]{};
    va_list args;
    va_start(args, fmt);
    const int n = Print(buf, fmt, args);
    va_end(args);
    ByteString result;
    result.Assign(buf, n);
    return result;
}

// 0xb92fa0
void ByteString::Lower() {
    for (auto p = Data(); p && *p; ++p)
        if (*p >= 'A' && *p <= 'Z') *p += 32;
}

// 0xb93090 (edx=left, eax=right)
bool ByteString::operator<(const ByteString& other) const {
    return std::strcmp(Text(), other.Text()) < 0;
}

// 0xb931e0
bool ByteString::Equal(const char* a, const char* b) {
    return a && b ? std::strcmp(a, b) == 0 : a == b;
}

// 0xb93220 stops as soon as ecx ends, even if eax has more text.
bool ByteString::StartsWithNoCase(const char* text, const char* prefix) {
    if (!text || !prefix) return text == prefix;
    while (*prefix) if (Upper(*text++) != Upper(*prefix++)) return false;
    return true;
}

// 0xb93330 reserves one more byte than the two strings and terminator.
ByteString ByteString::Concat(const char* a, const char* b) {
    ByteString result;
    const auto n = std::strlen(a), m = std::strlen(b);
    result.data_ = Allocate(n, m + 1);
    std::memcpy(result.Data(), a, n);
    std::memcpy(result.Data() + n, b, m + 1);
    return result;
}

// 0xb93560. 0xb93470 matches 0xb802d0 byte for byte. Convert individual
// 16-bit units, including each half of a surrogate pair, just as SC2 does.
ByteString ByteString::FromWide(const wchar_t* s) {
    ByteString result;
    if (s && *s) {
        const auto utf8 = STR_WideToUtf8(s);
        result.Assign(utf8.c_str(), utf8.size());
    }
    return result;
}

// 0xb935f0. A zero-length slice in mid-string passes 0 to Assign, so it
// takes the entire suffix. Invalid continuation bytes are skipped in runs.
ByteString ByteString::Substring(const char* text, int start, int count) {
    const char* begin = nullptr;
    const auto end = uint32_t(start) + uint32_t(count);
    for (uint32_t i = 0;; ++i) {
        if (i == uint32_t(start)) begin = text;
        if (i == end || !*text) break;
        do { ++text; } while ((*text & 0xc0) == 0x80);
    }
    ByteString result;
    if (begin) result.Assign(begin, text - begin);
    return result;
}

} // namespace gpg
