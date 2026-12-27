#include "PCProjectPlayback.h"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "StockAudioPackage.h"
#include <array>
#include <vector>
#include <new>

namespace Moho::audio {
namespace {
using Page=PCPlaybackPage;
struct Handle {
    HANDLE h=nullptr;
    Handle()=default;
    Handle(const Handle&)=delete;
    Handle& operator=(const Handle&)=delete;
    ~Handle() { if (h) CloseHandle(h); }
};
struct Attributes {
    LPPROC_THREAD_ATTRIBUTE_LIST list=nullptr;
    ~Attributes() { if (list) DeleteProcThreadAttributeList(list); }
};

class Player final : public ProjectPlayback {
    Handle child,request,response;
    Page* page=nullptr;
    uint32_t serial=0,speakers=2;
    bool ok=false;

    bool Exchange(Page::Action action,DWORD deadline) {
        page->action=action;
        page->serial=++serial;
        if (!SetEvent(request.h)) return false;
        HANDLE handles[]{response.h,child.h};
        return WaitForMultipleObjects(2,handles,FALSE,deadline)==WAIT_OBJECT_0 &&
               page->completed==serial && page->protocol==Page::version &&
               page->bytes==sizeof(Page) && page->speakers==speakers && !page->status;
    }
public:
    ~Player() override {
        if (child.h) {
            if (ok) {
                page->action=Page::Quit;
                SetEvent(request.h);
            }
            // Only the process created by this object can be closed here.
            if (WaitForSingleObject(child.h,ok?2000:0)==WAIT_TIMEOUT) {
                TerminateProcess(child.h,1);
                WaitForSingleObject(child.h,1000);
            }
        }
        if (page) UnmapViewOfFile(page);
    }
    unsigned Speakers() const override { return speakers; }
    bool RetryStereo() const {
        // Only retry a device format or event-system initialization failure.
        // A missing project, invalid executable or dead process stays failed.
        return speakers!=2 && page && serial && page->completed==serial &&
               (page->status==16 || page->status==17);
    }
    ProjectFrame& Frame() override { return page->frame; }
    bool Submit() override {
        if (ok) ok=Exchange(Page::Mix,5000);
        if (!ok && child.h && WaitForSingleObject(child.h,0)==WAIT_TIMEOUT)
            TerminateProcess(child.h,1);
        return ok;
    }
    bool Start(const std::filesystem::path& bin,std::string& error,unsigned layout,const StockAudioPackage* package) {
        if (!ProjectFrame::Supported(layout)) { error="Unsupported speaker configuration";return false; }
        speakers=layout;
        std::error_code ec;
        // Developer tests use their explicit sibling. The preview supplies
        // a verified resource from its own profile. Never search the data path.
        const auto exe=package?package->Path():bin/L"SC2-StockAudio32.exe";
        if (exe.empty()) { error="PC audio helper not ready";return false; }
        std::wstring image(32768,L'\0');
        auto imageLength=GetModuleFileNameW(nullptr,image.data(),DWORD(image.size()));
        if (!imageLength || imageLength>=image.size()) {
            error="Cannot locate player directory";
            return false;
        }
        image.resize(imageLength);
        if (!bin.is_absolute() ||
            !std::filesystem::equivalent(bin,std::filesystem::path(image).parent_path(),ec)) {
            error="Stock audio requires the player in the game's bin directory";
            return false;
        }
        const auto attributes=GetFileAttributesW(exe.c_str());
        if (attributes==INVALID_FILE_ATTRIBUTES ||
            (attributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY)) ||
            !std::filesystem::is_regular_file(exe,ec)) {
            error="Missing local stock audio runner";
            return false;
        }
        SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
        Handle section,owner;
        error="Creating private audio connection";
        section.h=CreateFileMappingW(INVALID_HANDLE_VALUE,&sa,PAGE_READWRITE,0,sizeof(Page),nullptr);
        request.h=CreateEventW(&sa,FALSE,FALSE,nullptr);
        response.h=CreateEventW(&sa,FALSE,FALSE,nullptr);
        if (!section.h || !request.h || !response.h ||
            !DuplicateHandle(GetCurrentProcess(),GetCurrentProcess(),GetCurrentProcess(),
                             &owner.h,SYNCHRONIZE,TRUE,0)) return false;
        void* view=MapViewOfFile(section.h,FILE_MAP_WRITE,0,0,sizeof(Page));
        if (!view) return false;
        page=::new(view) Page{};
        page->protocol=Page::version;
        page->bytes=sizeof(Page);
        page->speakers=speakers;

        SIZE_T length=0;
        InitializeProcThreadAttributeList(nullptr,1,0,&length);
        if (!length) return false;
        std::vector<unsigned char> store(length);
        Attributes attr;
        auto list=reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(store.data());
        if (!InitializeProcThreadAttributeList(list,1,0,&length)) return false;
        attr.list=list;
        HANDLE shared[]{section.h,request.h,response.h,owner.h};
        if (!UpdateProcThreadAttribute(list,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                       shared,sizeof(shared),nullptr,nullptr)) return false;
        std::wstring command=L"\""+exe.wstring()+L"\" --local-audio";
        for (auto h:shared) command+=L" "+std::to_wstring(reinterpret_cast<uintptr_t>(h));
        STARTUPINFOEXW si{};
        si.StartupInfo.cb=sizeof(si);
        si.lpAttributeList=list;
        PROCESS_INFORMATION pi{};
        error="Starting stock audio runner";
        const BOOL launched=CreateProcessW(exe.c_str(),command.data(),nullptr,nullptr,TRUE,
            EXTENDED_STARTUPINFO_PRESENT|CREATE_NO_WINDOW,nullptr,bin.c_str(),&si.StartupInfo,&pi);
        for (auto h:shared) SetHandleInformation(h,HANDLE_FLAG_INHERIT,0);
        if (!launched) return false;
        child.h=pi.hProcess;
        CloseHandle(pi.hThread);
        if (!(ok=Exchange(Page::Initialize,30000))) {
            DWORD code=0;
            GetExitCodeProcess(child.h,&code);
            if (page->status==4) error="Stock audio requires the supported PC version of SupremeCommander2.exe";
            else if (page->status==5 || page->status==6)
                error="Stock audio requires the original SC2 and SC2_DLC1 event projects";
            else error="Stock project initialization failed (status "+std::to_string(page->status)+
                       ", process "+std::to_string(code)+")";
            return false;
        }
        error.clear();
        return true;
    }
};
}
std::unique_ptr<ProjectPlayback> OpenPCPlayback(const std::filesystem::path& bin,std::string& error,unsigned speakers,
                                                const StockAudioPackage* package) {
    auto player=std::make_unique<Player>();
    if (player->Start(bin,error,speakers,package)) return player;
    if (player->RetryStereo()) {
        player=std::make_unique<Player>();
        if (player->Start(bin,error,2,package)) return player;
    }
    return nullptr;
}
} // namespace Moho::audio
#else
namespace Moho::audio {
std::unique_ptr<ProjectPlayback> OpenPCPlayback(const std::filesystem::path&,std::string& error,unsigned,const StockAudioPackage*) {
    error="The stock PC event runtime requires Windows";
    return nullptr;
}
}
#endif
