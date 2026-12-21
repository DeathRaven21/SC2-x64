// gpg text reader and writer: literal 64-bit port of exe 0xb83290 .. 0xb83730. Two small helpers over a gpg::Stream
// that translate line endings. They have no RTTI names; the names here are descriptive.
#pragma once
#include "gpg/Stream.h"
#include <string>

namespace gpg {

class TextReader {               // {+0 stream, +4 translate}
public:
    TextReader(Stream* stream, bool translate) : mStream(stream), mTranslate(translate) {}   // 0xb83290 (eax = this, ecx = stream, stack = translate)
    // 0xb832a0 (esi = this): the next character or -1. With translation a CR, and a CR LF pair, come out as LF.
    int ReadChar();
    // 0xb83320 (esi = this, stack = result): one line including its end. The end is LF for "\n"; for "\r\n" it is
    // LF with translation and CR LF without; a lone CR ends the line too (as LF with translation, CR without).
    std::string ReadLine();
    Stream* mStream;
    bool mTranslate;
};

class TextWriter {               // {+0 stream, +4 mode, +8 last character was CR}
public:
    enum Mode { kRaw = 0, kLF = 1, kCRLF = 2, kCR = 3 };
    explicit TextWriter(Stream* stream) : mStream(stream) {}   // 0xb83490 (eax = this, ecx = stream)
    // 0xb834a0 (esi = this): a line end in the current mode (nothing for a mode above 3).
    void WriteNewline();
    // 0xb83550 (al = character, ecx = this): in raw mode the byte itself; otherwise CR and LF each become a line
    // end, except that an LF straight after a CR is dropped.
    void WriteChar(char c);
    // 0xb83650 (ecx = data, eax = length, stack = this)
    void Write(const char* data, unsigned length);
    // 0xb83680 (eax = &text, stack = this)
    void Write(const std::string& text);
    // 0xb836c0 (stack = this, format, ...)
    void Printf(const char* format, ...);
    Stream* mStream;
    int mMode = kCRLF;
    bool mLastWasCR = false;
};

} // namespace gpg
