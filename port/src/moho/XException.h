// Moho::XException: literal 64-bit port of exe 0x405120 .. 0x405350 (vtable 0x133a8b0).
// A std::runtime_error that remembers where it was thrown: up to 32 return addresses, turned into text the first
// time what() is called.
// 32-bit layout: std::runtime_error (0x28 bytes), [+0x28] void* callstack[32], [+0xa8] count, [+0xac] std::string
// message (MSVC layout, 0x1c bytes); size 0xc8.
#pragma once
#include "Callstack.h"
#include <stdexcept>
#include <string>

namespace Moho {

class XException : public std::runtime_error {
public:
    explicit XException(const char* message);                             // 0x405120: captures the current call stack
    XException(const char* message, void* const* callstack, int count);   // 0x405270: takes a call stack captured elsewhere
    ~XException() override;                                               // 0x405210 (deleting form 0x4051f0)
    const char* what() const noexcept override;                           // 0x405350

    void* mCallstack[32];
    int mCallstackCount;
    mutable std::string mMessage;      // empty until the first what()
};

} // namespace Moho
