#pragma once
#include "ScopedWeakPtr.h"
#include "ScriptObject.h"

namespace Moho {
class CMauiControl;

// 0x18ecc2c is shared by all frames. A control may appear more than once.
// The input query and the pointer event path prune expired links on demand.
class MauiCaptureStack {
public:
    using Link=ScopedWeakPtr<CScriptObject>;

    void Add(CMauiControl*);                                                   // 0x9b6c00
    void Remove(CMauiControl*);                                                // 0x9b6c90
    CMauiControl* Current();                                                   // 0x9b6d40
    bool Any() const { return !mStack.empty(); }                               // 0x9b6d80
    void Clear() { mStack.clear(); }                                          // 0x9b6da0

    const std::vector<Link>& Entries() const { return mStack; }
    void Insert(std::size_t index,CMauiControl*);                             // 0x9b89c0
    void Erase(std::size_t index,std::size_t count);                         // 0x9b8a00
private:
    void Prune();                                                              // 0x9b6e50
    std::vector<Link> mStack;
};

MauiCaptureStack& MAUI_InputCaptures();                                        // 0x1087430
} // namespace Moho
