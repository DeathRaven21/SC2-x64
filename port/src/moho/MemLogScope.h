// Log indentation and the scoped "MEM: %i bytes ..." logger: literal 64-bit port of exe 0x406120 .. 0x406340.
// The original callers (0x5b3140, 0x873a30, 0x874350) wrap a loading step in one of these objects with a format
// such as "MEM: %i bytes PATH MANAGER"; when the object goes out of scope it logs the format with one number.
// The exe has no names for any of this; the names here are descriptive.
// 32-bit layout of the scope object: [+0x00] std::string format (0x1c), [+0x1c] 0x34 bytes of memory statistics,
// [+0x50] log category; size 0x54.
#pragma once
#include <string>

namespace Moho {

extern std::string gLogIndent;        // 0x18caf74: depth * width spaces. Written here, read by nothing in the exe.
extern int gLogIndentDepth;           // 0x18caf90
extern int gLogIndentWidth;           // 0x18caf94: 4

// Push and pop update the shared depth and text together. The returned
// address is stable. Inspect the contents only while all writers are idle.
std::string* LogIndentInit();         // 0x406120: what the exe's start-up code runs for these three globals
std::string* LogIndentPush();         // 0x406170
std::string* LogIndentPop();          // 0x406210

class MemLogScope {
public:
    explicit MemLogScope(const std::string& format);     // 0x4062e0
    ~MemLogScope();                                       // 0x406340

    std::string mFormat;
    // Memory statistics at construction. In the shipped exe nothing fills them in (the constructor leaves them
    // as they are and the destructor compares against a zeroed block), so the number logged there is whatever was
    // on the stack, negated. The port zeroes them, which makes the logged number 0.
    int mStats[13];
    int mLogCategory;
};

} // namespace Moho
