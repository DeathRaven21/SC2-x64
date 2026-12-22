#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace ingamechat {
using U=std::uint32_t;
inline void Check(bool condition,int line=__builtin_LINE()) {
    if (!condition) { std::fprintf(stderr,"chat check %d\n",line);std::abort(); }
}
constexpr const char* names[]{"cb_chat_team","rg_navbtns","label_teamchat_color","g_chat",
                              "label_popup_area","editbox_chat","label_chat_area"};
constexpr const char* actions[]{"ChatSubmitPress","ChatClosePress","ChatCheckTeam"};
constexpr const char* commands[]{"UIChatShow","UIChatHide"};
constexpr auto script="function LOC(value) assert(value=='<LOC label_rb_chat_team_0000>TEAM') "
                      "return 'LOCALIZED TEAM TITLE' end";
constexpr int count=7;

struct Trial {
    U i;
    bool Pad() const { return i%23==17; }
    bool Visible() const { return i&1; }
    bool Active() const { return i&2; }
    bool Hidden() const { return i%7==4; }
    bool Observer() const { return i%11==7; }
    bool World() const { return i%13!=0; }
    bool AllowsToggle() const { return i%5!=4; }
    bool Has(int j) const { return (j!=4 && j!=6) || ((i+j)%13)!=6; }
    bool Team() const { return i&4; }
    std::string Player() const {
        return (i%4==2?"long_local_player_":"p")+std::to_string(i);
    }
    std::string Message() const {
        constexpr const char* messages[]{"hello","", "line one\nline two","long input with a percent %s","abc","x"};
        return messages[(i/5)%6];
    }
};
inline unsigned Color(const char* name) {
    std::printf(" c%s",name);
    if (!std::strcmp(name,"label_all_chat")) return 0xff543211;
    Check(!std::strcmp(name,"label_team_chat"));return 0xaa1166bb;
}
inline const char* Text(const char* key) {
    std::printf(" t%s",key);
    if (!std::strcmp(key,"team_only_players")) return "Team only";
    Check(!std::strcmp(key,"all_players"));return "Playfield participants";
}
inline void Sent(U channel,const char* message) { std::printf(" sent%d{%s}",int(channel),message); }
inline void Attached(bool shown,bool visible,bool group,bool popup,bool focus,bool team,U channel,
                     unsigned color,unsigned labelColor,const char* label,const char* input) {
    std::printf(" %u%u%u%u%u%u.%u.%x.%x[%s,%s]",unsigned(shown),unsigned(visible),
            unsigned(group),unsigned(popup),unsigned(focus),unsigned(team),channel,color,labelColor,label,input);
}
inline void Registration(const char* name,const char* help) { std::printf(" [%s %s]",name,help); }

template<class Backend> int Run(int argc,char** argv) {
    Backend subject;
    U n=argc>1?U(std::atoi(argv[1])):512;
    for (U i=0;i<n;++i) {
        Trial t{i};
        std::printf("%u",i);
        subject.Init(t);
        if (!t.Pad()) {
            subject.Command(true);subject.State();
            subject.Checkbox(t.Team());
            subject.Dispatch(2,21,0);
            subject.State();
            subject.Content(t.Message());
            subject.Dispatch(0,1,35);
            subject.State();
            subject.Dispatch(0,22,1);
            subject.State();
            subject.Content("typed again");
            subject.Dispatch(0,9,13);
            subject.State();
            subject.Dispatch(0,9,13);
            subject.State();
            if (t.World()) {
                subject.Toggle(i&1,i&2,i&4);subject.State();
                subject.Toggle(true,false,false);subject.State();
            }
            subject.Command(true);
            subject.Dispatch(1,22,2);subject.State();
            subject.Dispatch(1,22,1);subject.State();
            subject.Command(false);
            subject.History();
        }
        subject.Finish();
        std::putchar('\n');
    }
    return 0;
}
} // namespace ingamechat
