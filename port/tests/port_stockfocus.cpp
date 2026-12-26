// Standalone entry point for check_stockfullscreen.py. The player and
// renderer run unmodified. The foreground process explicitly permits its
// companion to activate the companion's own visible window once.
#define SC2_BIN_PREVIEW
#include "port_stockplay.cpp"
#include <cwchar>

namespace {
HWND companion=nullptr;
bool granted=false,away=false,back=false;
void CALLBACK CheckFocus(HWND,UINT,UINT_PTR,DWORD) {
    auto active=GetForegroundWindow();
    DWORD pid=0;
    if (!active || !GetWindowThreadProcessId(active,&pid)) return;
    if (active==companion && granted && !away) {
        away=true;
        std::puts("Player observed foreground transfer");
    }
    if (pid!=GetCurrentProcessId()) return;
    wchar_t kind[64]{};
    if (!GetClassNameW(active,kind,64) || std::wcscmp(kind,L"SC2StockPlay")) return;
    if (away && !back) {
        back=true;
        std::puts("Player observed foreground recovery");
    }
    if (granted) return;
    wchar_t caption[512]{};
    if (!GetWindowTextW(active,caption,512) || !std::wcsstr(caption,L"Running")) return;
    DWORD helper=0;
    if (!GetWindowThreadProcessId(companion,&helper) || !helper || helper==pid) return;
    wchar_t title[96]{};
    if (!GetWindowTextW(companion,title,96) ||
        std::wcscmp(title,L"SC2 focus recovery check")) return;
    if (AllowSetForegroundWindow(helper)) {
        granted=true;
        std::puts("Companion ready for focus test");
    }
}
}

int main(int argc,char** argv) {
    if (argc<4 || std::strcmp(argv[1],"--game")) return 2;
    wchar_t value[32]{};
    if (!GetEnvironmentVariableW(L"SC2_TEST_FOCUS_WINDOW",value,32)) return 2;
    companion=reinterpret_cast<HWND>(std::wcstoull(value,nullptr,10));
    if (!IsWindow(companion)) return 2;
    const auto timer=SetTimer(nullptr,0,100,CheckFocus);
    if (!timer) return 2;
    int code=RunSC2Player(argc,argv);
    KillTimer(nullptr,timer);
    return code;
}
