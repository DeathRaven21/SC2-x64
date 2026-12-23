#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace challengepanel {
using U=std::uint32_t;
using Id=std::uint64_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
inline U Bits(float f) { U u;std::memcpy(&u,&f,4);return u; }
enum Parts : unsigned { Accept,Reject,RejectLabel,Name,Avatar,Current,Next,Count };
constexpr const char* names[]{"b_accept","b_reject","label_reject","player_name_label",
                               "challenger_avatar","current_multiplier_value","new_multiplier_value"};
constexpr const char* actions[]{"AcceptChallenge","RejectChallenge"};
struct Trial {
    U n;
    bool Active() const { return n%3; }
    bool Visible() const { return n%5<3; }
    bool Controller() const { return n%23==4; }
    bool Session() const { return n%17!=5; }
    bool Lazy() const { return n%4==1; }
    bool Attach() const { return !Lazy() && n%7==3; }
    Id Player() const { return 0x9234567811112222ull+Id(n); }
    unsigned Rounds() const { return n%11==4?~0u:n%4; }
    const char* Label() const { return n%37==9?"":n%4==3?"an_extremely_long_challenger_name":"guest"; }
};
inline std::string Localize(const char* table,const char* key) {
    Check(!std::strcmp(table,"pc_matchmaking_messages"));
    if (!std::strcmp(key,"reject_challenge")) return "Reject(%u)";
    Check(!std::strcmp(key,"forfeit_challenge"));
    return "Forfeit_challenge_after_%u";
}
inline void State(bool active,bool visible,bool accept,bool reject,bool avatar,float time,float delay,
                  const std::string& who,const std::string& now,const std::string& next,const std::string& choice) {
    std::printf("[%u%u%u%u%u %x %x %s %s %s %s]",U(active),U(visible),U(accept),U(reject),U(avatar),
                Bits(time),Bits(delay),who.c_str(),now.c_str(),next.c_str(),choice.c_str());
}
template<class API> void Exercise(API& api,Trial trial) {
    std::printf("%u ",trial.n);
    api.Begin();
    api.Show(true,trial.Label(),trial.Player());
    api.Show(true,"ignored",0);
    api.Report();
    if (trial.Session() && !trial.Controller()) {
        for (float delta:{1.5f,0.f,.25f,0.f,.375f}) {
            api.Step(delta);
            api.Report();
        }
        switch (trial.n%6) {
        case 0: case 1: api.Choose(trial.n%2==0);break;
        case 2: api.Clear();api.Step(.25f);break;
        case 3: api.Show(false,"",0);break;
        case 4: api.Step(20.f);api.Report();api.Step(1.f);break;
        case 5: api.Step(23.f);break;
        }
        api.Report();
        api.Reopen();
        api.Show(true,"again",trial.Player()+1);
        api.Step(.125f);
        api.Report();
        if (trial.n%7!=2) api.Show(false,"",0);
    }
    api.End();
    std::puts("");
}
} // namespace challengepanel
