#pragma once
#include "ConsoleArgs.h"
#include <memory>

namespace gpg { struct RRef; }

namespace Moho {
class CSimConVarInstanceBase {
public:
    explicit CSimConVarInstanceBase(const std::string& name) : mName(name) {}  // 0x62ac10
    virtual ~CSimConVarInstanceBase()=default;                               // 0x62ac20
    virtual void Apply(const ConsoleArgs&)=0;
    virtual void* Value()=0;
    virtual gpg::RRef Ref()=0;
    const std::string mName;
};

// A slot is empty until its first access in the owning simulation.
struct SimConsoleState {
    bool mCheatsEnabled=false;                                                // +0x906
    std::vector<unsigned> mRequesters;                                        // +0x908
    std::vector<std::string> mNames;                                          // name in player entry at +0x944
    unsigned mSender=0xff;                                                    // +0x954
    std::vector<std::unique_ptr<CSimConVarInstanceBase>> mValues;               // +0x9f8
    std::vector<std::string> mMessages;                                        // +0xaa8
};
} // namespace Moho
