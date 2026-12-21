#pragma once
#include <string>

namespace Moho {

// One frame of the script debugger's call stack.
struct ScrActivation {
    ScrActivation()=default;                                                  // 0x4e4780
    ScrActivation(const std::string& source,const std::string& name,int line)
        : mSource(source),mName(name),mLine(line) {}                         // 0x4e47d0
    virtual ~ScrActivation()=default;                                         // 0x4e4850

    std::string mSource,mName;
    int mLine=-1;
};

struct ScrBreakpoint {
    ScrBreakpoint()=default;                                                  // 0x4e48a0
    explicit ScrBreakpoint(const std::string& text) { Parse(text); }          // 0x4e4900
    ScrBreakpoint(const std::string& source,int line)
        : mEnabled(true),mSource(source),mLine(line) {}                      // 0x4e4960
    virtual ~ScrBreakpoint()=default;                                         // 0x4e49a0

    void Parse(const std::string& text);                                      // 0x4e49d0
    std::string Format() const;                                               // 0x4e4b70

    bool mEnabled=false;
    std::string mSource;
    int mLine=-1;
};

} // namespace Moho
