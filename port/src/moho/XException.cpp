// See XException.h.
#include "XException.h"
#include <algorithm>
#include <cstring>

namespace Moho {

// 0x405120 (stack = this, message)
XException::XException(const char* message) : std::runtime_error(std::string(message)), mCallstackCount(0) {
    mCallstackCount = static_cast<int>(PLAT_GetCallStack(0x20, mCallstack));
}

// 0x405270 (esi = this, stack = message, callstack, count). The original
// limits the copy to 32 frames but retains the requested count. Keep what()
// within the captured array even if a caller supplies an invalid count.
XException::XException(const char* message, void* const* callstack, int count)
    : std::runtime_error(std::string(message)), mCallstackCount(callstack ? std::clamp(count,0,32) : 0) {
    if (mCallstackCount)
        std::memcpy(mCallstack,callstack,size_t(mCallstackCount)*sizeof(void*));
}

// 0x405210 (esi = this): the message string, then the std::runtime_error part.
XException::~XException() = default;

// 0x405350 (ecx = this): the text given to the constructor; when a call stack was captured, followed by
// "\n\nOriginal callstack:\n\n" and the formatted stack. Built once and kept.
const char* XException::what() const noexcept {
    if (mMessage.size() == 0) {
        const char* base = std::runtime_error::what();
        mMessage.assign(base, strlen(base));
        if (mCallstackCount != 0) {
            mMessage.append("\n\nOriginal callstack:\n\n", 0x17);
            std::string stack = PLAT_FormatCallstack(mCallstackCount, mCallstack);
            mMessage.append(stack, 0, std::string::npos);
        }
    }
    return mMessage.c_str();
}

} // namespace Moho
