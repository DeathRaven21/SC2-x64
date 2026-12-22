#pragma once
#include "steamcallback_fixture.h"
#include <cwchar>
#include <string>

namespace steamowner {
using namespace steamcallback;
struct Trial {
    U index,round=0;
    Id Key(U extra) const { return (Id(gsmreceive::Bits(index,extra))<<32)|gsmreceive::Bits(index+3,extra); }
    std::int64_t Ticks() const {
        std::printf(" ticks");
        return std::int64_t(Key(0));
    }
    bool Init() const {
        std::printf(" init");
        return index%7!=1;
    }
    bool Subscription() const {
        std::printf(" subscription");
        return (index+round)%7!=0;
    }
    static void Denied(bool active) { Check(active);std::printf(" denied"); }
    bool Installed(U app) const {
        std::printf(" dlc%u",app);
        Check(app==0x9cc7 || app==0x9cc8 || app==0x9cbd);
        return (app+index+round)%5==0;
    }
    bool Monitor() const {
        std::printf(" monitor");
        return index%5==0;
    }
    Id User() const {
        std::printf(" user");
        return index%7==2?Id(1)<<55:Key(1);
    }
    std::string Name(Id id) const {
        std::printf(" name%llx",Wide(id));
        return "OfflinePersona"+std::to_string(id);
    }
    bool Played(Id id,Id& lobby) const {
        std::printf(" played%llx",Wide(id));
        lobby=index%4==2?0:0x180000000000000ULL+index;
        return index%4!=1;
    }
    Id Players() const {
        std::printf(" players");
        return index%4==3?0:Key(7+round);
    }
    static void Warning(void(*hook)(int,const char*)) {
        std::printf(" warn");
        hook(1,"synthetic warning");
    }
    static void Leave(Id lobby) { std::printf(" leave%llx",Wide(lobby)); }
    static void Voice() { std::printf(" voice"); }
    static void Stats() { std::printf(" stats"); }
    static void Achievements() { std::printf(" achievements"); }
    static void Boards() { std::printf(" boards"); }
    const char* Language() const {
        std::printf(" language");
        const char* const locales[]={"english","german","schinese","pt-br","","a long locale with spaces"};
        return locales[index%6];
    }
    static void Overlay(const char* name) { std::printf(" overlay(%s)",name); }
    static void UserOverlay(const char* name,Id id) {
        std::printf(" user(%s,%llx)",name,Wide(id));
    }
    static void Shutdown() { std::printf(" shutdown"); }
    static const wchar_t* Directory() {
        std::printf(" directory");
        return L"Synthetic";
    }
    static void Error(const char* text,const char* title) {
        std::printf(" dialog(%s|%s)",text,title);
    }
};
template<class Host> int Run(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Trial t{i};
        std::printf("%u",i);
        {
            Host host(t);
            host.Show();
            host.Overlay(t.Key(55));
            host.Ready(true);
            host.Ready(false);
            host.Close();
            host.Disconnect();
            host.Overlay(1);
            host.Show();
            ++t.round;
            if (t.Init() && U(t.User())) {
                host.Connect();
                host.Show();
                if (i%3==1) host.Connect();
            }
            host.Close();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace steamowner
