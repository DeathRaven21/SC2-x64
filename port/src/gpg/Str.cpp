// See include/gpg/Str.h.
#include "gpg/Str.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace gpg {

// 0xb80240
const char* STR_DecodeUtf8Char(const char* text, wchar_t* out) {
    const unsigned char* in = reinterpret_cast<const unsigned char*>(text);
    unsigned char b = *in;
    unsigned short c = static_cast<unsigned short>(static_cast<signed char>(b));
    const unsigned char* p = in + 1;
    if (static_cast<signed char>(b) >= 0) { *out = c; return reinterpret_cast<const char*>(p); }
    if ((b & 0xe0) == 0xc0) {
        c = static_cast<unsigned short>((b & 0x1f) << 6);
    } else {
        unsigned v;
        if ((b & 0xf0) == 0xe0) {
            v = b & 0xf;
        } else {
            if ((b & 0xf8) != 0xf0) { *out = c; return reinterpret_cast<const char*>(p); }
            c = 0;
            if ((*p & 0xc0) != 0x80) { *out = c; return reinterpret_cast<const char*>(p); }
            v = *p & 0x3f;
            p = in + 2;
        }
        c = static_cast<unsigned short>(v << 12);
        if ((*p & 0xc0) != 0x80) { *out = c; return reinterpret_cast<const char*>(p); }
        c = static_cast<unsigned short>(c | ((*p & 0x3f) << 6));
        p++;
    }
    b = *p;
    if ((b & 0xc0) == 0x80) { p++; c = static_cast<unsigned short>(c | (b & 0x3f)); }
    *out = c;
    return reinterpret_cast<const char*>(p);
}

// 0xb802d0
char* STR_EncodeUtf8Char(wchar_t wc, char* limit, char* dest) {
    unsigned short c = static_cast<unsigned short>(wc);
    if (c < 0x80) {
        if (limit != nullptr && dest + 1 > limit) return dest;
        dest[0] = static_cast<char>(c);
        return dest + 1;
    }
    if (c < 0x800) {
        if (limit != nullptr && dest + 2 > limit) return dest;
        dest[0] = static_cast<char>((c >> 6) | 0xc0);
        dest[1] = static_cast<char>((c & 0x3f) | 0x80);
        return dest + 2;
    }
    if (limit != nullptr && dest + 3 > limit) return dest;
    dest[0] = static_cast<char>((c >> 12) | 0xe0);
    dest[1] = static_cast<char>(((c >> 6) & 0x3f) | 0x80);
    dest[2] = static_cast<char>((c & 0x3f) | 0x80);
    return dest + 3;
}

// 0xb80390
int STR_Utf8Len(const char* text) {
    const unsigned char* p = reinterpret_cast<const unsigned char*>(text);
    int n = 0;
    while (*p != 0) {
        do { p++; } while ((*p & 0xc0) == 0x80);
        n++;
    }
    return n;
}

// 0xb803c0
std::string STR_WideToUtf8(const wchar_t* text) {
    std::string result;
    if (text != nullptr) {
        for (; *text != 0; text++) {
            char buf[4];
            char* end = STR_EncodeUtf8Char(*text, buf + 4, buf);
            result.append(buf, static_cast<size_t>(end - buf));
        }
    }
    return result;
}

// 0xb80460
std::wstring STR_Utf8ToWide(const char* text) {
    std::wstring result;
    if (text == nullptr) return result;
    wchar_t c;
    text = STR_DecodeUtf8Char(text, &c);
    while (c != 0) {
        result.push_back(c);
        text = STR_DecodeUtf8Char(text, &c);
    }
    return result;
}

// 0xb80570
std::string STR_Utf8SubString(const char* text, int start, int count) {
    const char* begin = nullptr;
    const unsigned char* p = reinterpret_cast<const unsigned char*>(text);
    // The x86 add wraps. A range ending before its start must not
    // turn into a string constructed from a null pointer.
    int end = static_cast<int>(static_cast<unsigned>(start) + static_cast<unsigned>(count));
    if (start < 0 || (end >= 0 && end < start)) return {};
    for (int i = 0;; i++) {
        if (i == start) begin = reinterpret_cast<const char*>(p);
        if (i == end) break;
        if (*p == 0) {
            if (begin == nullptr) return std::string();
            break;
        }
        do { p++; } while ((*p & 0xc0) == 0x80);
    }
    return std::string(begin, static_cast<size_t>(reinterpret_cast<const char*>(p) - begin));
}

// 0xb80600
int STR_Utf8ByteOffset(const char* text, int characters) {
    const unsigned char* start = reinterpret_cast<const unsigned char*>(text);
    const unsigned char* p = start;
    int n = 0;
    unsigned char b = *start;
    while (b != 0 && n < characters) {
        b = *p;
        while (b != 0) {
            b = p[1];
            p++;
            if ((b & 0xc0) != 0x80) break;
        }
        n++;
        b = *p;
    }
    return static_cast<int>(p - start);
}

// 0xb80670: 256 bytes on the stack first, then a heap block that doubles until the text fits.
std::string STR_VPrintf(const char* format, va_list args) {
    std::string result;
    char local[0x100];
    int n = _vsnprintf(local, 0x100, format, args);
    if (n == -1) {
        std::vector<char> big;
        size_t count = 0x100;
        do {
            count *= 2;
            big.resize(count);
            n = _vsnprintf(big.data(), count, format, args);
        } while (n == -1);
        result.append(big.data(), static_cast<size_t>(n));
    } else {
        result.append(local, static_cast<size_t>(n));
    }
    return result;
}

// 0xb80640
std::string STR_Printf(const char* format, ...) {
    va_list args;
    va_start(args, format);
    std::string result = STR_VPrintf(format, args);
    va_end(args);
    return result;
}

static bool IsTrimSpace(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

// 0xb80960
std::string STR_Trim(const char* text) {
    std::string result;
    if (text != nullptr) {
        while (IsTrimSpace(*text)) text++;
        result.assign(text, strlen(text));
        size_t n = result.size();
        while (n != 0 && IsTrimSpace(result[n - 1])) n--;
        result.erase(n, std::string::npos);
    }
    return result;
}

// 0xb80a60
int STR_Xtoi(const char* text) {
    int v = 0;
    if (text != nullptr) {
        for (char c = *text; c != 0; c = *++text) {
            // the original multiplies first and returns the shifted value when the character is not a digit
            v = static_cast<int>(static_cast<unsigned>(v) * 16u);
            if (static_cast<unsigned char>(c - '0') < 10) v += c - '0';
            else if (static_cast<unsigned char>(c - 'A') < 6) v += c - 'A' + 10;
            else if (static_cast<unsigned char>(c - 'a') < 6) v += c - 'a' + 10;
            else return v;
        }
    }
    return v;
}

// 0xb80ac0
int STR_Atoi(const char* text) {
    if (text == nullptr) return 0;
    if (_strnicmp(text, "0x", 2) == 0) return STR_Xtoi(text + 2);
    return atoi(text);
}

// 0xb80b00
std::string STR_ToUpper(const char* text) {
    std::string result;
    result.reserve(strlen(text));
    for (; *text != 0; text++) {
        int c = *text;
        if (static_cast<unsigned>(c - 'a') < 26u) c -= 0x20;
        result.push_back(static_cast<char>(c));
    }
    return result;
}

// 0xb80bd0
std::string STR_ToLower(const char* text) {
    std::string result;
    result.reserve(strlen(text));
    for (; *text != 0; text++) {
        int c = *text;
        if (static_cast<unsigned>(c - 'A') < 26u) c += 0x20;
        result.push_back(static_cast<char>(c));
    }
    return result;
}

// 0xb80ca0
bool STR_EndsWith(const char* text, const char* suffix) {
    size_t tl = strlen(text), sl = strlen(suffix);
    return sl < tl && strcmp(text + (tl - sl), suffix) == 0;
}

// 0xb80d50
bool STR_EndsWithNoCase(const char* text, const char* suffix) {
    size_t tl = strlen(text), sl = strlen(suffix);
    return sl < tl && _stricmp(text + (tl - sl), suffix) == 0;
}

// 0xb80de0
bool STR_IsIdentifier(const char* text) {
    char c = *text++;
    if (c == 0 || !((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_')) return false;
    for (c = *text; c != 0; c = *text) {
        text++;
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return false;
    }
    return true;
}

// 0xb80e30
int STR_WildStep(const char** text, const char** pattern) {
    const unsigned char* t = reinterpret_cast<const unsigned char*>(*text);
    const unsigned char* p = reinterpret_cast<const unsigned char*>(*pattern);
    for (unsigned char pc = *p; pc != 0; pc = *p) {
        p++;
        if (pc == '?') {
            unsigned char tc = *t++;
            if (tc == 0) return 3;
            if (static_cast<signed char>(tc) < 0) {
                while ((*t & 0xc0) == 0x80) t++;                 // one whole UTF-8 character
            }
        } else if (pc == '*') {
            *text = reinterpret_cast<const char*>(t);
            *pattern = reinterpret_cast<const char*>(p);
            return 2;
        } else {
            unsigned char tc = *t++;
            if (tc != pc) return tc != 0 ? 0 : 3;
        }
    }
    return *t != 0 ? 4 : 1;
}

// 0xb80eb0
int STR_WildMatch(const char* text, const char* pattern) {
    int r = STR_WildStep(&text, &pattern);
    if (r != 2) return r;
    for (;;) {
        char pc = *pattern;
        if (pc != '*' && pc != '?') {
            while (*text != pc) {                                // skip to the next place the run could start
                if (*text == 0) return 3;
                text++;
            }
        }
        r = STR_WildStep(&text, &pattern);
        if (r == 2) continue;                                    // next '*': positions were stored
        if (r != 0 && r != 4) return r;
        text++;                                                  // mismatch or text left over: retry one byte further
    }
}

// 0xb81020
std::string STR_ChopLast(const char* text, char ch) {
    if (text == nullptr || *text == 0) return std::string();
    size_t n = strlen(text);
    if (ch == 0 || text[n - 1] == ch) n--;
    return std::string(text, n);
}

// 0xb807b0
bool STR_GetToken(const char** cursor, const char* delimiters, std::string* token) {
    const char* p = *cursor;
    int c = *p;
    for (;;) {
        if (c == 0) { token->clear(); *cursor = nullptr; return false; }
        if (strchr(delimiters, c) == nullptr) break;
        c = *++p;
    }
    const char* begin = p;
    c = *++p;
    while (c != 0 && strchr(delimiters, c) == nullptr) c = *++p;
    token->assign(std::string(begin, static_cast<size_t>(p - begin)), 0, std::string::npos);
    if (c != 0) p++;
    *cursor = p;
    return true;
}

// 0xb808c0
void STR_GetTokens(const char* text, const char* delimiters, std::vector<std::string>* out) {
    std::string token;
    const char* cursor = text;
    while (STR_GetToken(&cursor, delimiters, &token)) out->push_back(token);
}

// 0xb80f90
int STR_Replace(std::string* text, const char* find, const char* replacement) {
    size_t findLen = strlen(find), replLen = strlen(replacement);
    int count = 0;
    size_t pos = 0;
    for (;;) {
        pos = text->find(find, pos, strlen(find));
        if (pos == std::string::npos) break;
        text->replace(pos, findLen, replacement, strlen(replacement));
        pos += replLen;
        count++;
    }
    return count;
}

const std::string kWordSeparators(" \n\t\r", 4);

// 0xb810a0
std::string STR_GetWordSeparators() { return std::string(kWordSeparators, 0, std::string::npos); }

// 0xb810d0
int STR_PrevWord(const std::string& text, int index) {
    if (STR_Utf8Len(text.c_str()) <= 1) return 0;
    int result = index;
    const char* base = text.c_str();
    const char* p = base + STR_Utf8ByteOffset(base, index);
    bool inWord = false;
    for (;;) {
        // back one character. [The original also looks at the byte in front of the text here; the port stops at
        // the start, which is the same whenever that outside byte is not 10xxxxxx.]
        do { p--; } while (p >= base && (static_cast<unsigned char>(*p) & 0xc0) == 0x80);
        if (p < base) return result;
        bool separator = kWordSeparators.find(p, 0, 1) != std::string::npos;
        if (inWord) { if (separator) return result; }
        else if (!separator) inWord = true;
        result--;
    }
}

// 0xb811c0
int STR_NextWord(const std::string& text, int index) {
    int n = STR_Utf8Len(text.c_str());
    if (index >= n || n == 0) return n;
    int result = index;
    const char* base = text.c_str();
    const unsigned char* p = reinterpret_cast<const unsigned char*>(base) + STR_Utf8ByteOffset(base, index);
    bool pastWord = false;
    do {
        bool separator = kWordSeparators.find(reinterpret_cast<const char*>(p), 0, 1) != std::string::npos;
        if (pastWord) { if (!separator) return result; }
        else if (separator) pastWord = true;
        result++;
        if (*p != 0) {
            do { p++; } while ((*p & 0xc0) == 0x80);
        }
    } while (*p != 0);
    return result;
}

} // namespace gpg