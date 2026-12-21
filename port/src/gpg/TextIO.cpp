// gpg text reader and writer: literal 64-bit port. See include/gpg/TextIO.h.
#include "gpg/TextIO.h"
#include "gpg/Str.h"
#include <cstdarg>

namespace gpg {

namespace {
// Puts a byte back that GetByte just returned (inlined in the original): through the buffer when it can.
void UnGet(Stream* s, int byte) {
    if (s->mReadPos != s->mReadStart) s->mReadPos--;
    else s->VirtUnGetByte(byte);
}
} // namespace

int TextReader::ReadChar() {
    int c = mStream->GetByte();
    if (!mTranslate || c != '\r') return c;
    int next = mStream->GetByte();
    if (next != '\n' && next != -1) UnGet(mStream, next);
    return '\n';
}

std::string TextReader::ReadLine() {
    std::string line;
    for (;;) {
        int c = mStream->GetByte();
        if (c == -1) return line;
        if (c == '\n') {
            line.append(1, '\n');
            return line;
        }
        if (c == '\r') {
            int next = mStream->GetByte();
            if (next == '\n') {
                if (!mTranslate) line.append(1, '\r');
                line.append(1, '\n');
                return line;
            }
            if (next != -1) UnGet(mStream, next);
            line.append(1, mTranslate ? '\n' : '\r');
            return line;
        }
        line.append(1, static_cast<char>(c));
    }
}

void TextWriter::WriteNewline() {
    switch (mMode) {
    case kRaw:
    case kLF:
        mStream->PutByte('\n');
        break;
    case kCRLF:
        mStream->PutByte('\r');
        mStream->PutByte('\n');
        break;
    case kCR:
        mStream->PutByte('\r');
        break;
    default:
        break;
    }
}

void TextWriter::WriteChar(char c) {
    if (mMode == kRaw) {
        mStream->PutByte(c);
        return;
    }
    if (c == '\n') {
        if (mLastWasCR) mLastWasCR = false;
        else WriteNewline();
    } else if (c == '\r') {
        mLastWasCR = true;
        WriteNewline();
    } else {
        mLastWasCR = false;
        mStream->PutByte(c);
    }
}

void TextWriter::Write(const char* data, unsigned length) {
    for (unsigned i = 0; i < length; i++) WriteChar(data[i]);
}

void TextWriter::Write(const std::string& text) {
    for (size_t i = 0; i < text.size(); i++) WriteChar(text[i]);
}

void TextWriter::Printf(const char* format, ...) {
    va_list args;
    va_start(args, format);
    std::string text = STR_VPrintf(format, args);
    va_end(args);
    Write(text);
}

} // namespace gpg
