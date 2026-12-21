#include "gpg/NamedRegistry.h"
#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace gpg {
int FormatBounded(char* dest, unsigned capacity, const char* format, ...) {
    va_list args;
    va_start(args, format);
    int n = _vsnprintf_s(dest, capacity, _TRUNCATE, format, args);
    va_end(args);
    return n < 0 ? int(capacity) : n;
}

void NamedRegistry::Reset() {
    mReady = true;
    for (auto& p : mItems) p = nullptr;
}
void NamedRegistry::Add(void* item, const char* name) {
    if (!mReady) Reset();
    for (unsigned i = 0; i < 20; ++i) {
        if (mItems[i]) continue;
        mItems[i] = item;
        // 0xb7c8d0 uses strlen(name)+1 without checking the 128-byte slot.
        size_t n = std::strlen(name);
        FormatBounded(mNames[i], n < 128 ? unsigned(n + 1) : 128, "%s", name);
        return;
    }
}
void NamedRegistry::Remove(void* item) {
    for (void*& p : mItems) {
        if (p == item) {
            p = nullptr;
            return;
        }
    }
}
void NamedRegistry::Visit(float v, Action action) {
    for (void* p : mItems) if (p) action(p, v);
}
} // namespace gpg
