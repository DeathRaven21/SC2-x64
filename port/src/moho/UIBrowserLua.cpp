#include "UIBrowserLua.h"
#include "DiskBootstrap.h"
#include "gpg/Str.h"

namespace Moho {
namespace {
wchar_t Fold(wchar_t c) { return c>=L'A' && c<=L'Z'?c+(L'a'-L'A'):c; }

bool SameProtocol(const wchar_t* a,const wchar_t* b) {
    while (*a && Fold(*a)==Fold(*b)) { ++a; ++b; }
    return *a==*b;
}

int OpenURL(lua_State* L) {                                                   // 0xa46df0
    auto& host=*static_cast<UIBrowserHost*>(LuaBindingContext(L));
    auto url=gpg::STR_Utf8ToWide(LuaArgument(L,1).ToString());
    auto protocol=host.ParseProtocol(url.c_str());                             // wxURL, 0xa3aa50
    if (protocol) {
        for (const auto& allowed:host.Protocols()) {
            if (!SameProtocol(protocol->c_str(),allowed.c_str())) continue;
            host.Open(L"open",url.c_str(),1);
            break;
        }
    }
    return 0;
}

const LuaBinding binding{"OpenURL","OpenURL(string) - open the default browser window to the specified URL",OpenURL};
} // namespace

std::vector<std::wstring> UIBrowserHost::Protocols() const { return DISK_Protocols(); }

UIBrowserBindings::UIBrowserBindings(LuaInitGroups& groups,UIBrowserHost& host)
    : mOpen(groups.user,binding,"<global>",nullptr,&host) {}
void RegisterUIBrowserLua(lua_State* L,UIBrowserHost& host) {
    RegisterLuaBindings(L,&binding,1,&host);
}
} // namespace Moho
