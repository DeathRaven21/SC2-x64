#pragma once
#include "LuaBindings.h"
#include <string>
#include <vector>

namespace Moho {

class CommandLine {
public:
    // Copy all arguments except the executable name.
    CommandLine(int argc,const char* const* argv);
    // Case-insensitive first match with enough following arguments.
    // A miss leaves a supplied output vector unchanged.
    bool Find(const char* option,int count=0,std::vector<std::string>* out=nullptr) const;
    std::string Join() const;

    void (*log)(const char* option) = nullptr;
    static const LuaBinding bindings[2];
    void Register(lua_State*);
private:
    std::size_t FirstValue(const char* option,int count) const;
    static int GetArg(lua_State*);
    static int HasArg(lua_State*);
    std::vector<std::string> mArguments;
};

} // namespace Moho
