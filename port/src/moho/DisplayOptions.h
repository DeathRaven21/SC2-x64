#pragma once
#include <array>
#include <string>
#include <vector>

namespace Moho {
class CommandLine;

// The final empty string terminates each list in the PC image. An option
// with a higher-priority spelling wins regardless of command-line order.
struct DisplayAliases {
    std::array<std::string,5> prefix{"/","-","+","\\"};                         // 0x10944f0
    std::array<std::string,2> adapter{"adapter"};                                // 0x10945f0
    std::array<std::string,3> maximize{"maximize","maximized"};                   // 0x1094670
    std::array<std::string,4> dual{"dual","multi","two"};                       // 0x1094720
    std::array<std::string,5> head{"head","monitor","mon","display"};           // 0x10947f0
    std::array<std::string,2> fullscreen{"fullscreen"};                          // 0x10948f0
    std::array<std::string,4> windowed{"windowed","window","size"};              // 0x1094960
    std::array<std::string,3> safe{"safe","safemode"};                          // 0x1094a20
    static const DisplayAliases& Get();
};

class DisplayOptions {
public:
    using Values=std::vector<std::string>;
    explicit DisplayOptions(const CommandLine& input):command(input) {}
    bool Adapter(Values&) const;                                                // 0xc9cb20
    bool Maximize() const;                                                      // 0xc9cb40
    bool DualHead(Values&) const;                                               // 0xc9cbb0
    bool Fullscreen(Values&) const;                                             // 0xc9ccb0
    bool Windowed(Values&) const;                                               // 0xc9cd20
    bool SafeMode() const;                                                      // 0xc9cd90
private:
    const CommandLine& command;
    bool Find(const std::string* qualifiers,const std::string* names,int count,
              Values& args) const;                                             // 0xc9c920
};
} // namespace Moho
