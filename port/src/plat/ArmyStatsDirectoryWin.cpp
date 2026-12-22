#include "gpg/Str.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <cstdlib>

namespace {
int CALLBACK Initialize(HWND window,UINT message,LPARAM,LPARAM data) {
    if (message==BFFM_INITIALIZED && data) SendMessageW(window,BFFM_SETSELECTIONW,TRUE,data);
    return 0;
}
} // namespace

// The retail wxDirDialog uses the current user's Desktop as its initial path.
std::string PLAT_PickArmyStatsDirectory() {
    auto* profile=_wgetenv(L"USERPROFILE");
    std::wstring start=profile ? std::wstring(profile)+L"\\Desktop":L"";
    BROWSEINFOW info{};
    info.lpszTitle=L"Dump snap shot data to";
    info.ulFlags=BIF_RETURNONLYFSDIRS|BIF_EDITBOX;
    info.lpfn=Initialize;
    if (!start.empty()) info.lParam=reinterpret_cast<LPARAM>(start.c_str());
    auto* selected=SHBrowseForFolderW(&info);
    if (!selected) return {};
    wchar_t dir[MAX_PATH]{};
    bool ok=SHGetPathFromIDListW(selected,dir);
    ILFree(selected);
    return ok ? gpg::STR_WideToUtf8(dir):std::string();
}
