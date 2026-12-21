#pragma once

namespace gpg {
// 0x18c9900, 0x18c9950 and 0x18ca780. Descriptive name. The executable has
// a single instance, with 20 pointers followed by 20 names of 128 bytes.
class NamedRegistry {
public:
    using Action = void (*)(void*, float);
    void Reset();                          // 0xb7c860
    // Full/missing entries are ignored instead of a debug break at 0xb7c8f0/0xb7c941.
    void Add(void* item, const char* name); // 0xb7c8d0
    void Remove(void* item);               // 0xb7c930
    void Visit(float v, Action action);    // 0xb7c810, original calls 0xed8660
    void* At(unsigned i) const { return mItems[i]; }
    const char* Name(unsigned i) const { return mNames[i]; }
private:
    void* mItems[20]{};
    char mNames[20][128]{};
    bool mReady = false;
};

// 0xb7c840. On truncation the result is the capacity including the terminator.
int FormatBounded(char* dest, unsigned capacity, const char* format, ...);
} // namespace gpg
