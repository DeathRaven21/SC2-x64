// gpg text archives: literal 64-bit port of exe 0xb6aa40 .. 0xb6b760. See include/gpg/Archive.h.
#include "gpg/Archive.h"
#include "gpg/Str.h"
#include "FloatText.h"
#include "gpg/Decimal.h"
#include <cerrno>
#include <istream>
#include <limits>
#include <ostream>

namespace gpg {

// ---------------------------------------------------------------------------------------------------------------
// TextReadArchive

TextReadArchive::TextReadArchive(const std::shared_ptr<std::istream>& stream) : mHold(stream), mStream(stream.get()) {
    mStream->exceptions(std::ios_base::failbit | std::ios_base::badbit);
}

void TextReadArchive::ReadBytes(char* data, unsigned size) {
    for (unsigned i = 0; i < size; i++) {
        std::string word;
        *mStream >> word;
        data[i] = static_cast<char>(STR_Xtoi(word.c_str()));
    }
}

void TextReadArchive::ReadBool(bool* out) { *mStream >> *out; }
// char and unsigned char are read as an int, and its low byte is stored.
void TextReadArchive::ReadChar(char* out) { int v = 0; *mStream >> v; *out = static_cast<char>(v); }
void TextReadArchive::ReadUChar(unsigned char* out) { int v = 0; *mStream >> v; *out = static_cast<unsigned char>(v); }
void TextReadArchive::ReadShort(short* out) { *mStream >> *out; }
void TextReadArchive::ReadUShort(unsigned short* out) { *mStream >> *out; }
void TextReadArchive::ReadInt(int* out) { *mStream >> *out; }
void TextReadArchive::ReadUInt(unsigned* out) { *mStream >> *out; }
void TextReadArchive::ReadLong(long* out) { *mStream >> *out; }
void TextReadArchive::ReadULong(unsigned long* out) { *mStream >> *out; }
void TextReadArchive::ReadInt64(long long* out) { *mStream >> *out; }
void TextReadArchive::ReadUInt64(unsigned long long* out) { *mStream >> *out; }

void TextReadArchive::ReadFloat(float* out) {
    std::string word;
    *mStream >> word;
    if (word.compare(0, word.size(), "1.#INF", 6) == 0) {
        *out = std::numeric_limits<float>::infinity();       // 0x1518c30
        return;
    }
    // The original numeric facet (0xb6e590) stops at the first character
    // outside decimal syntax. A hex or 'D' exponent suffix is left unread.
    // An incomplete E exponent instead fails the entire extraction.
    size_t pos = 0;
    auto sign = [&] { if (word[pos] == '+' || word[pos] == '-') ++pos; };
    auto digits = [&] {
        const size_t start = pos;
        while (word[pos] >= '0' && word[pos] <= '9') ++pos;
        return pos - start;
    };
    sign();
    size_t count = digits();
    if (word[pos] == '.') { ++pos; count += digits(); }
    if (!count) return;
    if (word[pos] == 'e' || word[pos] == 'E') {
        ++pos;
        sign();
        if (!digits()) return;
    }
    word.resize(pos);
    // 0xefb70c checks the double conversion's errno before the x87 store
    // at 0xefb1f7. A valid single-precision subnormal must survive.
    const int saved = errno;
    errno = 0;
    double v = STR_Strtod(word.c_str());
    if (!errno) *out = static_cast<float>(v);
    errno = saved;
}

void TextReadArchive::ReadString(std::string* out) {
    *mStream >> std::ws;
    mStream->get();                              // the opening quote, not checked
    out->clear();
    for (;;) {
        int c = mStream->get();                  // the end of the stream throws (see the constructor)
        if (c == -1) continue;
        if (c == '"') return;
        if (c != '\\') {
            out->push_back(static_cast<char>(c));
            continue;
        }
        c = mStream->get();
        if (c == 'n') out->push_back('\n');
        else if (c == 't') out->push_back('\t');
        else if (c == '"') out->push_back('"');
        else if (c == '\\') out->push_back('\\');
        else {
            unsigned value = static_cast<unsigned>(c - '0');
            if (value >= 8) continue;            // an unknown escape is dropped
            // up to two more octal digits
            for (int n = 0; n < 2; n++) {
                int d = mStream->get();
                if (static_cast<unsigned>(d - '0') > 7) {
                    mStream->putback(static_cast<char>(d));
                    break;
                }
                value = static_cast<unsigned>(d - '0') + value * 8;
            }
            out->push_back(static_cast<char>(value));
        }
    }
}

int TextReadArchive::NextToken() {
    char c = 0;
    *mStream >> c;
    switch (c) {
    case '*': return kTokenExisting;
    case 'N': return kTokenNewObject;
    case '{': return kTokenObject;
    case '}': return kTokenEnd;
    default: return kTokenNull;                  // '0' and everything else
    }
}

// ---------------------------------------------------------------------------------------------------------------
// TextWriteArchive

TextWriteArchive::TextWriteArchive(const std::shared_ptr<std::ostream>& stream) : mHold(stream), mStream(stream.get()) {}

void TextWriteArchive::WriteBytes(const char* data, unsigned size) {
    unsigned onLine = 0;
    for (unsigned i = 0; i < size; i++) {
        *mStream << STR_Printf("%02x", static_cast<unsigned char>(data[i]));
        onLine++;
        if (onLine == 32) {
            *mStream << '\n';
            onLine = 0;
        } else {
            mStream->put(' ');                   // unformatted, as in the original (0xb6c120)
            if ((onLine & 3) == 0) mStream->put(' ');
        }
    }
    if (onLine != 0) *mStream << '\n';
}

void TextWriteArchive::WriteBool(bool v) { *mStream << v << ' '; }
void TextWriteArchive::WriteChar(char v) { *mStream << static_cast<int>(v) << ' '; }
void TextWriteArchive::WriteUChar(unsigned char v) { *mStream << static_cast<int>(v) << ' '; }
void TextWriteArchive::WriteShort(short v) { *mStream << v << ' '; }
void TextWriteArchive::WriteUShort(unsigned short v) { *mStream << v << ' '; }
void TextWriteArchive::WriteInt(int v) { *mStream << v << ' '; }
void TextWriteArchive::WriteUInt(unsigned v) { *mStream << v << ' '; }
void TextWriteArchive::WriteLong(long v) { *mStream << v << ' '; }
void TextWriteArchive::WriteULong(unsigned long v) { *mStream << v << ' '; }
void TextWriteArchive::WriteInt64(long long v) { *mStream << v << ' '; }
void TextWriteArchive::WriteUInt64(unsigned long long v) { *mStream << v << ' '; }

// 0x4dd050 uses the default stream formatting, %.6g in the original CRT.
void TextWriteArchive::WriteFloat(float v) {
    *mStream << FloatText(v, FloatFormat::General6).data << ' ';
}
void TextWriteArchive::WriteString(const std::string& text) {
    mStream->put('"');                          // the quotes and plain characters go out unformatted (0xb6c120)
    size_t count = text.size();
    for (size_t i = 0; i < count; i++) {
        char c = text[i];
        if (c == '\n') *mStream << "\\n";
        else if (c == '\t') *mStream << "\\t";
        else if (c == '"') *mStream << "\\\"";
        else if (c == '\\') *mStream << "\\\\";
        else if (static_cast<unsigned char>(c - 0x20) < 0x5f) mStream->put(c);
        else *mStream << "\\" << STR_Printf("%03o", static_cast<unsigned char>(c));
    }
    mStream->put('"');
    *mStream << '\n';
}

void TextWriteArchive::WriteToken(int token) {
    static const char kChars[] = "}N0*{";        // 0x13a5dec
    *mStream << kChars[token] << ' ';
}

} // namespace gpg
