#pragma once
#include "mainmenu_fixture.h"

namespace skirmishsignals {
using mainmenu::U;
using mainmenu::Check;
struct Trial {
    U i;
    bool Controller() const { return i&1; }
    bool Hosting() const { return i&2; }
    bool Label() const { return i&4; }
    bool Disconnect() const { return i&8; }
    bool Repeat() const { return i&16; }
    const char* Initial() const { return i&32?"Earlier message":""; }
    const char* Player() const {
        constexpr const char* names[]{"","Alex","A very long name!","%d player"};
        return names[i/64%4];
    }
    const char* Message() const {
        constexpr const char* lines[]{"","%s text","line\nnext line","Long text for the lobby chat"};
        return lines[i/256%4];
    }
    const char* Disconnected() const {
        // The original strips exactly seven characters. Its substring helper
        // cannot handle a negative count for a malformed shorter translation.
        constexpr const char* labels[]{"{name} disconnected","1234567","1234567x","1234567disconnected \xc3\xa9"};
        return labels[i/1024%4];
    }
};
inline Trial trial{};
inline std::string Localize(const char* table,const char* key) {
    Check(!std::strcmp(table,"host_game") && !std::strcmp(key,"player_disconnected"));
    std::printf(" loc");
    return trial.Disconnected();
}
inline void Sent(bool value,const char* text) {
    std::printf(" sent%d[%s]",int(value),text?text:"(null)");
}
inline void Bottom(const char* text) { std::printf(" bottom[%s]",text); }
inline void Current() { std::printf(" ."); }
inline void Status(bool map,bool slots,bool launch,bool lost,bool kicked,bool transitioning) {
    std::printf(" %d%d%d%d%d%d",int(map),int(slots),int(launch),int(lost),int(kicked),int(transitioning));
}
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial={i};
        std::printf("%u",i);
        T engine;
        engine.Actions(true);
        engine.Listen(false);
        engine.Listen(true);
        if (trial.Repeat()) engine.Listen(true);
        engine.Actions(false);
        engine.Listen(false);
        engine.Submit();
        for (int id:{2,3,4,7,8,11,10,5,6,9,13}) {
            std::printf(" %d/%u",id,engine.Notify(id));
            engine.Dump();
        }
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishsignals
