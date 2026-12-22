#pragma once
#include "scgamedisconnect_fixture.h"
#include <vector>

namespace scgamedesync {
using scgameowner::Check;
using scgameowner::U;
struct Trial {
    U i;
    bool Ranked() const { return i&1; }
    bool Summary() const { return i&2; }
    bool Scores() const { return i&4; }
    bool Campaign() const { return i%7==1; }
    bool Detach() const { return i%11==6; }
    bool World() const { return i%13!=4; }
    bool Driver() const { return World() && i%5!=3; }
    int Focus() const { return int(i%3)-1; }
    bool Army() const { return i%7!=0; }
    bool Quit() const { return i%9!=4; }
    bool Accept() const { return i%5!=4; }
    bool SyncLog() const { return i&8; }
    std::vector<std::string> Names() const {
        std::vector<std::string> names;
        const char* cases[]{"Long name for a player","",u8"Étoile","Target 2","%s"};
        for (U n=0;n<(i/3)%7;++n) names.emplace_back(cases[(i+n)%5]);
        return names;
    }
};
inline std::string Label(const char* table,const char* key) {
    if (!table) {
        Check(!std::strcmp(key,"dialog_ok"));
        return "OK";
    }
    if (!std::strcmp(table,"multiplayer_over")) {
        Check(!std::strcmp(key,"you_have_won"));
        return "Victory";
    }
    Check(!std::strcmp(table,"desync_menu"));
    if (!std::strcmp(key,"desync_menu_DesyncMsg")) return "Out of sync";
    if (!std::strcmp(key,"desync_menu_DesyncResume")) return "Resume";
    Check(!std::strcmp(key,"desync_menu_DesyncQuit"));
    return "Quit the match now";
}
inline void Show(std::string text,const char* first,const char* second,bool callback,bool waiting,bool pause) {
    for (char& c:text) if (c=='\n') c='|';
    std::printf(" [%s](%s,%s)%u%u%u",text.c_str(),first?first:"-",second?second:"-",
                U(callback),U(waiting),U(pause));
}
inline void Initialize() { std::printf(" init"); }
inline void Populate() { std::printf(" populate"); }
inline void Activate(bool value) { std::printf(" show%u",U(value)); }
inline void Status(bool dismissed,bool lost,bool summary,bool exiting) {
    std::printf(" %u%u%u%u",U(dismissed),U(lost),U(summary),U(exiting));
}
template<class Test> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):256;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Test test;
    for (U i=0;i<n;++i) {
        std::printf("%u",i);
        test.Step(Trial{i});
        std::putchar('\n');
    }
    return 0;
}
} // namespace scgamedesync
