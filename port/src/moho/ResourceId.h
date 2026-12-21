#pragma once
#include <string>

namespace Moho {

// The lexical setter normalizes slashes and ASCII case. An archive, in
// contrast, contains a string already in the representation to preserve.
class RResId {
public:
    RResId() = default;
    explicit RResId(const char* name) { Assign(name); }
    void Assign(const char*);                                                 // 0x4d5da0
    std::string mName;
};

void RegisterResourceId();

} // namespace Moho
