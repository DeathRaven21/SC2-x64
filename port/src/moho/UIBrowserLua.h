#pragma once
#include "LuaBinder.h"
#include <optional>
#include <string>
#include <vector>

namespace Moho {
// The UI host owns the wxURL parser and the shell request. Failure to
// construct a URL is distinct from a valid URL with an empty protocol.
struct UIBrowserHost {
    virtual ~UIBrowserHost()=default;
    virtual std::optional<std::wstring> ParseProtocol(const wchar_t* url)=0;
    virtual std::vector<std::wstring> Protocols() const;
    virtual void Open(const wchar_t* operation,const wchar_t* url,int show)=0;
};
struct UIBrowserBindings {
    UIBrowserBindings(LuaInitGroups&,UIBrowserHost&);
private:
    CScrLuaBinder mOpen;
};
void RegisterUIBrowserLua(lua_State*,UIBrowserHost&);
} // namespace Moho
