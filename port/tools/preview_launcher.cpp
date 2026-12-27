// Windows entry point linked into the player. Stock audio can use a separate 32-bit helper.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <exception>
#include <filesystem>
#include <fstream>
#include <io.h>
#include <share.h>
#include <string>
#include <vector>

#define PREVIEW_VERSION 26
#define SC2_TEXT_(n) #n
#define SC2_TEXT(n) SC2_TEXT_(n)

int RunSC2Player(int argc,char** argv);
#ifdef SC2_PC_AUDIO_EMBEDDED
// Only an installed launch with a private profile may install the audio companion.
static std::filesystem::path previewProfile;
const std::filesystem::path& PreviewProfile() { return previewProfile; }
#endif

namespace {
namespace fs=std::filesystem;
using std::wstring;

#ifdef _WIN64
constexpr auto title=L"Supreme Commander 2  |  x64 preview";
constexpr auto profileFolder=L"SC2-x64";
constexpr auto banner="SC2-x64-" SC2_TEXT(PREVIEW_VERSION) " combined Windows player\n";
#else
constexpr auto title=L"Supreme Commander 2  |  x86 preview";
constexpr auto profileFolder=L"SC2-x86";
constexpr auto banner="SC2-x86-" SC2_TEXT(PREVIEW_VERSION) " combined Windows player\n";
#endif

wstring Wide(const std::string& text) {
    if (text.empty()) return {};
    auto page=CP_UTF8;
    int n=MultiByteToWideChar(page,MB_ERR_INVALID_CHARS,text.c_str(),-1,nullptr,0);
    if (!n) {
        page=CP_ACP;
        n=MultiByteToWideChar(page,0,text.c_str(),-1,nullptr,0);
    }
    if (!n) return L"See the launch log for details.";
    wstring value(n,0);
    MultiByteToWideChar(page,0,text.c_str(),-1,value.data(),n);
    value.resize(n-1);
    return value;
}

int Fail(const wstring& message,bool hidden,int code=1) {
    if (hidden) std::fwprintf(stderr,L"%ls\n",message.c_str());
    else MessageBoxW(nullptr,message.c_str(),title,
                     MB_OK|MB_ICONERROR|MB_SETFOREGROUND);
    return code;
}

fs::path ImageDirectory() {
    wstring file(32768,0);
    DWORD n=GetModuleFileNameW(nullptr,file.data(),DWORD(file.size()));
    if (!n || n==file.size()) return {};
    file.resize(n);
    return fs::path(file).parent_path();
}

bool OpenLog(const fs::path& path) {
    // A GUI executable can start without CRT output descriptors. Allocate
    // them first and share one file position across stdout and stderr.
    if (!std::freopen("NUL","w",stdout) || !std::freopen("NUL","w",stderr)) return false;
    FILE* file=_wfsopen(path.c_str(),L"wt",_SH_DENYWR);
    if (!file) return false;
    bool linked=_dup2(_fileno(file),_fileno(stdout))==0 &&
                _dup2(_fileno(file),_fileno(stderr))==0;
    std::fclose(file);
    if (linked) std::setvbuf(stderr,nullptr,_IONBF,0);
    return linked;
}

wstring LastErrorLine(const fs::path& log) {
    std::fflush(stdout);
    std::fflush(stderr);
    std::ifstream stream(log);
    std::string line,reason;
    while (std::getline(stream,line)) {
        if (line.rfind("Game data error ",0)==0 || line.rfind("Invalid display request ",0)==0 ||
            line.rfind("Skirmish window failed at ",0)==0) reason=line;
    }
    return Wide(reason.substr(0,1024));
}
} // namespace

int main(int argc,char** argv) {
    // Keep the explicit developer interface and its redirected streams.
    if ((argc>1 && !std::strcmp(argv[1],"--game")) ||
        (argc>=4 && !std::strncmp(argv[3],"--",2) &&
         !_stricmp(fs::path(argv[2]).filename().string().c_str(),"effects.scd")))
        return RunSC2Player(argc,argv);
    const bool hidden=argc>1 && (!std::strncmp(argv[1],"--test-",7) ||
                                !std::strncmp(argv[1],"--check-",8) ||
                                !std::strncmp(argv[1],"--exercise",10) ||
                                !std::strncmp(argv[1],"--inspect",9));
    fs::path log;
    try {
        auto bin=ImageDirectory();
        if (bin.empty()) return Fail(L"Cannot locate the running game.",hidden);
        auto root=bin.parent_path();
        if (_wcsicmp(bin.filename().c_str(),L"bin"))
            return Fail(L"Extract the preview into the game's bin folder, beside SupremeCommander2.exe.",hidden);
        const wchar_t* local=_wgetenv(L"LOCALAPPDATA");
        if (!local || !*local || !fs::path(local).is_absolute())
            return Fail(L"Cannot find your local application data folder.",hidden);
        auto work=fs::path(local)/profileFolder/(L"Preview-"+std::to_wstring(PREVIEW_VERSION));
        fs::create_directories(work);
        log=work/L"last-launch.log";
        if (!OpenLog(log))
            return Fail(L"Cannot open the launch log. Check whether this preview is already running.\n\n"+
                        log.wstring(),hidden);
        std::fputs(banner,stderr);
        fs::current_path(work);
#ifdef SC2_PC_AUDIO_EMBEDDED
        previewProfile=work;
#endif
        for (const auto& required:{bin/L"SupremeCommander2.exe",root/L"toc.win.bdf",
                                   root/L"gamedata"/L"maps.scd"}) {
            if (fs::is_regular_file(required)) continue;
            std::fprintf(stderr,"Game data error Missing %s\n",required.filename().string().c_str());
            return Fail(L"Missing game file\n\n"+required.wstring()+
                        L"\n\nKeep the original PC installation and extract this preview into bin.",hidden,2);
        }
        auto location=root.string();
        char flag[]="--game";
        std::vector<char*> args{argv[0],flag,location.data()};
        args.insert(args.end(),argv+1,argv+argc);
        args.push_back(nullptr);
        int code=RunSC2Player(int(args.size())-1,args.data());
        if (!code || hidden) return code;
        auto reason=LastErrorLine(log);
        if (reason.empty()) reason=L"The player stopped with exit code "+std::to_wstring(code)+L".";
        return Fail(reason+L"\n\nLaunch log\n"+log.wstring(),false,code);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Startup failed %s\n",e.what());
        return Fail(Wide(e.what())+(log.empty()?wstring{}:L"\n\nLaunch log\n"+log.wstring()),hidden);
    }
}
