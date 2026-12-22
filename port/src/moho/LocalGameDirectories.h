#pragma once
#include <functional>
#include <string>

namespace Moho {
// The PC startup routine resets these three strings together. The local
// application directory uses the original publisher. The documents tree
// used for saves and replays has a separate current publisher.
struct GamePathNames {
    std::string publisher="Gas Powered Games";
    std::string game="Supreme Commander 2";
    std::string prefix="SC2";
    static GamePathNames& Get() { static GamePathNames names; return names; }
    void SetPublisher(const char* value) { publisher=value; }                  // 0xac9b00
    void SetGame(const char* value) { game=value; }                            // 0xac9b30
    void SetPrefix(const char* value) { prefix=value; }                        // 0xac9b60
};

struct LocalGameDirectories {
    std::function<bool(std::wstring&)> localAppData;
    std::function<void(const std::string&)> createDirectory;
    using Operation=std::function<int(unsigned,const char*,unsigned)>;

    std::string Game() const;                                                 // 0xacb710
    std::string Cache() const;                                                // 0xacb9c0
    // The host owns shell operations. The borrowed pattern is double-NUL
    // terminated. No shell call occurs without an explicit request handler.
    void RequestCacheClear(const Operation&) const;                            // 0xacbab0
};
} // namespace Moho
