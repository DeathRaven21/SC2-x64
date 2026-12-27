// Win32 companion for the installed PC libraries. The single Steam query
// is independent of audio. Audio uses only the local player's inherited handles.
#include "pc_audio_events.h"
#include "../../src/moho/VerifiedAudioFile.h"
#ifdef SC2_USE_STEAM_DLC
#include "installed_packs.h"
#endif
#include <cerrno>

namespace pcaudio {
namespace {
struct Installation {
    Moho::audio::VerifiedAudioFile game,main,dlc;
    // The PC comparison harness uses exact addresses. Never try another build.
    U load() {
        if (!game.check(L"SupremeCommander2.exe",20165632,
            "e80136ba3851ab6f37a8fb0b7fbcafd9d9276b2f1290911b554973d6a7477581")) return 4;
        if (!main.check(L"../sounds/win/fmod/SC2.fev",1612925,
            "700d3e8d2c5387233f0bfcddd111c5f349ae1df7b637e27e60fced14b2822f26")) return 5;
        if (!dlc.check(L"../sounds/win/fmod/SC2_DLC1.fev",41110,
            "b161b96a15a47715502a9dfc031ef6bd8752e28d0c318c0b1c6e9628a6835ac2")) return 6;
        if (!LoadOriginal("SupremeCommander2.exe")) return 7;
        setAudioServices();
        return 0;
    }
};

struct Session {
    HANDLE section=nullptr,request=nullptr,reply=nullptr,owner=nullptr;
    Page* page=nullptr;
    ~Session() { if (page) UnmapViewOfFile(page); }
    bool receive(DWORD timeout) {
        HANDLE wait[]{owner,request};
        return WaitForMultipleObjects(2,wait,FALSE,timeout)==WAIT_OBJECT_0+1 &&
               page->protocol==Page::version && page->bytes==sizeof(Page);
    }
    bool answer(U result) {
        page->status=result;
        page->completed=page->serial;
        return SetEvent(reply) && !result;
    }
    int serve() {
        page=static_cast<Page*>(MapViewOfFile(section,FILE_MAP_WRITE,0,0,sizeof(Page)));
        if (!page || !receive(30000) || page->action!=Page::Initialize) return 2;
        Installation installation;
        U result=installation.load();
        if (result) { answer(result);return int(result); }
        ClassicLocale32 locale;
        Events events;
        result=events.runtime.open(page->speakers);
        if (!answer(result)) return int(result);
        while (receive(INFINITE)) {
            if (page->action==Page::Quit) break;
            if (page->action!=Page::Mix) return 3;
            result=events.mix(page->frame);
            if (!answer(result)) return int(result);
        }
        return 0;
    }
};
} // namespace
} // namespace pcaudio

int main(int argc,char** argv) {
    SetErrorMode(SEM_NOGPFAULTERRORBOX|SEM_FAILCRITICALERRORS);
#ifdef SC2_USE_STEAM_DLC
    if (argc==2 && !std::strcmp(argv[1],"--installed-packs")) return stocksteam::QueryRetailPacks();
#endif
    if (argc!=6 || std::strcmp(argv[1],"--local-audio")) return 1;
    pcaudio::Session session;
    int i=2;
    for (HANDLE* slot:{&session.section,&session.request,&session.reply,&session.owner}) {
        char* end=nullptr;
        errno=0;
        auto value=std::strtoul(argv[i++],&end,10);
        if (errno || !value || !end || *end) return 1;
        *slot=reinterpret_cast<HANDLE>(value);
        DWORD flags=0;
        if (!GetHandleInformation(*slot,&flags) || !(flags&HANDLE_FLAG_INHERIT) ||
            !SetHandleInformation(*slot,HANDLE_FLAG_INHERIT,0)) return 1;
    }
    return session.serve();
}
