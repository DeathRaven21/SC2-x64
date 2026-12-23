// Standalone Windows entry point for the offline x64 preview.
// Build with the same llvm-mingw toolchain as the player, using
// -std=c++17 -O2 -static -municode -mwindows -luser32.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>

#ifndef PREVIEW_VERSION
#define PREVIEW_VERSION 23
#endif

namespace {
using std::wstring;

int Fail(const wstring& message) {
    MessageBoxW(nullptr,message.c_str(),L"Supreme Commander 2  |  x64 preview",
                MB_OK|MB_ICONERROR|MB_SETFOREGROUND);
    return 1;
}

bool File(const wstring& path) {
    const auto attributes=GetFileAttributesW(path.c_str());
    return attributes!=INVALID_FILE_ATTRIBUTES && !(attributes&FILE_ATTRIBUTE_DIRECTORY);
}

void Audio(const wstring& root) {
    if (GetEnvironmentVariableW(L"SC2_PCM_BANKS",nullptr,0)) return;
    const wstring dir=root+L"sound\\fsb";
    for (auto name:{L"Extra",L"SC2_AMB",L"SC2_AMB_Important",L"SC2_DLC1",L"SC2_Final_Sounds",
                    L"SC2_Final_Sounds_loops",L"SC2_MUSIC",L"SC2_VO",L"WEAPONS"})
        if (!File(dir+L"\\"+name+L".fsb")) return;
    SetEnvironmentVariableW(L"SC2_PCM_BANKS",dir.c_str());
}

wstring Error(DWORD code) {
    wchar_t text[512]{};
    FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM|FORMAT_MESSAGE_IGNORE_INSERTS,nullptr,
                   code,0,text,512,nullptr);
    return L"Windows error "+std::to_wstring(code)+L"\n"+text;
}
} // namespace

int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR,int) {
    wstring root(32768,0);
    auto n=GetModuleFileNameW(nullptr,root.data(),DWORD(root.size()));
    if (!n || n==root.size()) return Fail(L"Cannot locate the launcher.");
    root.resize(n);
    root.resize(root.find_last_of(L"\\/")+1);
    const auto version=std::to_wstring(PREVIEW_VERSION);
    const auto dir=root+L"engine\\port\\build\\play-preview-"+version;
    const auto exe=dir+L"\\port64_stockplay_"+version+L".exe";
    // A trailing backslash before a closing quote escapes it in the
    // Windows argument parser. Use "." for the directory of this launcher.
    const bool index=File(root+L"toc.win.bdf"),maps=File(root+L"gamedata\\maps.scd");
    const bool copy=File(root+L"SC2 Game Copy\\toc.win.bdf") && File(root+L"SC2 Game Copy\\gamedata\\maps.scd");
    const bool installed=(index && maps) || (!copy && (index || maps));
    const auto game=root+(installed ? L"." : L"SC2 Game Copy");
    for (const auto& path:{exe,dir+L"\\zlib1.dll",game+L"\\gamedata\\maps.scd",game+L"\\toc.win.bdf"})
        if (!File(path)) return Fail(L"Cannot find this file\n\n"+path+
            L"\n\nPut the launcher and engine in your game folder or beside SC2 Game Copy. "
            L"Extract the entire preview before playing.");
    // The player refuses to run with a working directory inside the
    // game tree. Keep the installation read-only after extraction.
    auto work=dir;
    if (installed) {
        wstring local(32768,0);
        auto count=GetEnvironmentVariableW(L"LOCALAPPDATA",local.data(),DWORD(local.size()));
        if (!count || count>=local.size())
            return Fail(L"Cannot locate your local application data folder.");
        local.resize(count);
        auto parent=local+L"\\SC2-x64";
        work=parent+L"\\Preview-"+version;
        for (const auto& path:{parent,work}) {
            if (CreateDirectoryW(path.c_str(),nullptr)) continue;
            auto code=GetLastError();
            auto attr=GetFileAttributesW(path.c_str());
            if (code!=ERROR_ALREADY_EXISTS || attr==INVALID_FILE_ATTRIBUTES ||
                !(attr&FILE_ATTRIBUTE_DIRECTORY))
                return Fail(L"Cannot create the local player folder.\n\n"+path+L"\n\n"+Error(code));
        }
    }
    Audio(root);
    auto command=L"\""+exe+L"\" --game \""+game+L"\" --frontend";
    const auto path=work+L"\\last-launch.log";
    SECURITY_ATTRIBUTES access{sizeof(SECURITY_ATTRIBUTES),nullptr,TRUE};
    HANDLE log=CreateFileW(path.c_str(),GENERIC_WRITE,FILE_SHARE_READ,&access,
                           CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (log==INVALID_HANDLE_VALUE) {
        auto code=GetLastError();
        if (code==ERROR_SHARING_VIOLATION)
            return Fail(L"This preview is already running or the launch log is open.\n\n"+path);
        return Fail(L"Cannot open the launch log.\n\n"+path+L"\n\n"+Error(code));
    }
    HANDLE input=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&access,
                             OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    STARTUPINFOW startup{};
    startup.cb=sizeof(startup);
    startup.dwFlags=STARTF_USESTDHANDLES;
    startup.hStdInput=input;
    startup.hStdOutput=startup.hStdError=log;
    PROCESS_INFORMATION child{};
    // The player's working directory owns its own profile, saves and recordings.
    BOOL launched=CreateProcessW(exe.c_str(),command.data(),nullptr,nullptr,TRUE,
                                 CREATE_NO_WINDOW,nullptr,work.c_str(),&startup,&child);
    DWORD code=launched?0:GetLastError();
    if (input!=INVALID_HANDLE_VALUE) CloseHandle(input);
    CloseHandle(log);
    if (!launched) return Fail(L"Cannot start the x64 player.\n\n"+exe+L"\n\n"+Error(code));
    CloseHandle(child.hThread);
    if (WaitForSingleObject(child.hProcess,INFINITE)!=WAIT_OBJECT_0 ||
        !GetExitCodeProcess(child.hProcess,&code)) code=GetLastError();
    CloseHandle(child.hProcess);
    if (code==0xc0000135u || code==0xc000007bu)
        return Fail(L"Windows could not load a required 64-bit library.\n\n"
                    L"Extract the entire preview ZIP, including zlib1.dll, and check "
                    L"the DirectX components supplied with the game "
                    L"(D3DX9_42.dll and XInput1_3.dll).");
    if (code==2) {
        HANDLE file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
                                FILE_ATTRIBUTE_NORMAL,nullptr);
        if (file!=INVALID_HANDLE_VALUE) {
            char line[2048]{};
            DWORD bytes=0;
            const bool ok=ReadFile(file,line,sizeof(line)-1,&bytes,nullptr)!=0;
            CloseHandle(file);
            std::string text(line,ok?bytes:0);
            if (text.rfind("Game data error ",0)==0) {
                text=text.substr(0,text.find_first_of("\r\n"));
                wchar_t why[2048]{};
                MultiByteToWideChar(CP_UTF8,0,text.c_str(),-1,why,2048);
                return Fail(wstring(why)+L"\n\nGame folder\n"+game+L"\n\nLaunch log\n"+path);
            }
        }
    }
    if (code) return Fail(L"The player stopped with exit code "+std::to_wstring(code)+
                         L".\n\nDetails are in\n"+path);
    return 0;
}
