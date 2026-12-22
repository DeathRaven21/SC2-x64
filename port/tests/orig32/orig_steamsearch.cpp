#include "steam_owner.h"
#include "../steamsearch_fixture.h"

namespace steamsearch32 {
using namespace steamowner32;
inline bool __cdecl Option(const char* key,U count) {
    if (!std::strcmp(key,"/steammonitor")) return false;
    return gamefinder32::Option(key,count);
}
inline U __thiscall Count(void*,U flags) { return steamsearch::Count(flags); }
inline void Prepare() {
    steamowner32::Prepare();
    HookJump(0x41f790,reinterpret_cast<void*>(Option));
    SetImport(0x10c5b40,reinterpret_cast<void*>(gamefinder32::Step));
    friends[3]=Func(Count);
    match[4]=Func(gamefinder32::Request);
    match[5]=Func(gamefinder32::String);
    match[6]=Func(gamefinder32::NumberFilter);
    match[7]=Func(gamefinder32::NearFilter);
    match[9]=Func(gamefinder32::Range);
    match[10]=Func(gamefinder32::Max);
    match[11]=Func(gamefinder32::At);
    match[18]=Func(gamefinder32::Value);
    match[27]=Func(gamefinder32::NeedData);
}
struct Original : Runtime {
    explicit Original(Trial& owner,gamefinder::Trial& trial):Runtime(owner) {
        gamefinder32::trial=&trial;
        gamefinder32::self=platform+0x530;
        gamefinder32::tick=0;
        B(0x18f2340)=trial.enabled();
    }
    void Add(const std::string& query) {
        U raw[7]{};
        raw[6]=15;
        Call(0x405770,{0,P(raw)},{P(query.data()),U(query.size())});
        Call(0xb03510,{0,P(raw)},{platform});
        Call(0x4034a0,{0,P(raw)});
        U f=gamefinder32::self;
        for (U p=Word(f+0x34);p<Word(f+0x38);p+=28)
            std::printf(" term(%s)",sti32::strings::Text(p).c_str());
    }
    void Clear() { Call(0xb03260,{0,0,0,0,platform}); }
    void Filter(U i) {
        Call(0xb03810,{0,0,0,0,platform},{gamefinder32::NameKey("Mode"),i-127,i%6-3});
        Call(0xb038c0,{0,0,0,0,platform},{gamefinder32::NameKey("SlotsInUse"),i});
    }
    void Begin(int kind,U distance,bool password,bool dlc) {
        SetImport(0x10c5b40,kind==1?reinterpret_cast<void*>(steamsearch::FriendStep):
                                       reinterpret_cast<void*>(gamefinder32::Step));
        Call(0xb03960,{0,platform},{Func(gamefinder32::Found),U(kind),distance,U(password),U(dlc)});
    }
    void Stop() { Call(0xb03c40,{0,0,0,0,0,platform}); }
    void Pump() { if (asyncnetwork32::schedule.pending) asyncnetwork32::Pump(); }
};
} // namespace steamsearch32
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    steamsearch32::Prepare();
    return steamsearch::Run<steamsearch32::Original>(argc,argv);
}
