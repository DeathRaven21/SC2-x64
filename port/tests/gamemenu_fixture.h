#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace gamemenu {
using U=std::uint32_t;
constexpr const char* actions[]{"MenuJoystickButtonHandler","RequestSaveGame","RequestEndGame","RequestResumeGame",
                                "RequestLoadGame","RequestRestart","RequestOptions","UpdateToolTip"};
constexpr const char* widgets[]{"b_save","b_load","b_restart","label_paused","rs_menu_wheel"};
constexpr const char* scenarios[]{"OP_UEF_01","MAP_TUT_01","tutorial_tut_02","long_scenario_name_TUT_part02"};
inline void Check(bool value) { if (!value) std::abort(); }
inline void Mark(char c,U v=0) { std::printf("%c%u ",c,v); }
inline std::string Localize(const char* table,const char* key) {
    return std::string(table?table:"ui")+"/"+key;
}
inline void Dialog(const char* text,const char* yes,const char* no,bool restart) {
    std::printf("confirm(%s,%s,%s,%u) ",text,yes,no,U(restart));
}
struct Trial {
    U n;
    bool Pad() const { return n&1; }
    bool Multi() const { return n&2; }
    bool Replay() const { return n&4; }
    bool Ready() const { return n%13!=0; }
    bool Score() const { return n&8; }
    bool Hidden() const { return n%19==0; }
    bool Active() const { return n%7!=0; }
    bool Controls(U i) const { return (n+7*i)%11!=1; }
    bool Extra() const { return n%3!=0; }
    U Scenario() const { return (n/16)%4; }
    bool ControllerBack() const { return n%5!=0; }
    U Manager() const { return (n/23)%3; } // absent, skirmish or campaign
    U ConfirmManager() const { return n%9?Manager():(n/9)%3; }
    bool InhibitRestart() const { return n%5==0; }
    bool Driver() const { return n%11!=0; }
    bool Army() const { return n%3!=2; }
    bool CanRestart() const { return n%7!=2; }
    U Phase() const { return n%15; }
    U Action() const { return (n/2+n/149)%8; }
    U Key() const { return n%5?1:0; }
    bool Options() const { return n%29==10; }
    bool Session() const { return n%7!=2; }
};
inline void Result(bool visible,bool open,U enabled,bool paused,bool input,U phase,bool exit) {
    std::printf("[%u%u %u %u%u %u%u] ",U(visible),U(open),enabled,U(paused),U(input),phase,U(exit));
}
template<class T> int Run(int argc,char** argv) {
    T driver;
    int count=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<count;++i) {
        Trial trial{U(i)};
        std::printf("%d ",i);
        driver.Begin(trial);
        driver.Show(true);
        driver.Inspect();
        if (trial.Extra()) driver.Show(true);
        driver.Toggle();
        driver.Show(true);
        driver.Inspect();
        Mark('d',driver.Press());
        driver.Confirm();
        driver.Inspect();
        driver.Show(false);
        driver.Inspect();
        driver.End();
        std::puts("");
    }
    return 0;
}
} // namespace gamemenu
