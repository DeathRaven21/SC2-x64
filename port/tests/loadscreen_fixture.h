#pragma once
#include <string>
#include <cstdlib>
#include <cstdio>
#include <cstring>

namespace loadscreen {
using U=unsigned;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"loading screen %d\n",line);std::abort(); }
}
inline U Bits(float value) { U result;std::memcpy(&result,&value,4);return result; }
inline U trial,draws;
inline U Player() { return trial%7?57u:~0u; }
inline bool Human() { return trial&2; }
inline bool Disconnected() { return trial&4; }
inline bool HasMusic() { return trial&8; }
inline void Notice(const char* name) { std::printf(" n%s",name); }
inline bool Controller() { return trial&1; }
inline bool Blocked() { return trial&2; }
inline bool Movie() { return trial&4; }
inline const char* Path() { return trial&8?"fail":"/game/synthetic_loading_movie.usm"; }
inline U Count() { return 1+trial%7; }
inline std::string Script() {
    return R"lua(
local settings={tip_refresh_seconds=)lua"+std::to_string(.25f*(trial%7))+R"lua(}
local tips={}
for i=1,)lua"+std::to_string(Count())+R"lua( do tips['tip_'..i]='message '..i end
function import(path)
    if path=='/lua/ui/loading_tips.lua' then
        return {loading_settings=settings,loading_tips=tips}
    end
    assert(path=='/lua/ui/frontendsettings.lua')
    return {frontend_settings={music={loading='fixture/music'}}}
end
function LOC(text) return 'translated '..text end
)lua";
}
inline U Random(U low,U high) {
    Check(low==1 && high==Count()+1);
    return 1+(trial+draws++/2)%Count();
}
inline void Evict(const char* path) { std::printf(" e%s",path); }
inline void Command(const char* key) { std::printf(" k%s",key); }
inline void Transition(bool visible) { std::printf(" v%d",visible); }
inline void Input(bool disabled) { std::printf(" i%d",disabled); }
inline void Pause(bool flag) { std::printf(" p%d",flag); }
inline void Keys(bool reload) { std::printf(" k%d",reload); }
inline void Sound(const char* name) {
    if (!std::strcmp(name,"fixture/music")) std::printf(" m");
    else {
        Check(!std::strcmp(name,"SC2/UI/Controller/snd_UI_controler_Mouse_Click_attack"));
        std::printf(" c");
    }
}
inline void Inspect(float interval,float timer,bool enabled,bool ready,bool pending,bool done,
                    bool visible,bool notice,bool panel,bool complete,bool tip,const std::string& text) {
    std::printf(" %.8x.%.8x %u:%d%d%d%d%d%d%d%d%d[%s]",Bits(interval),Bits(timer),
                draws,enabled,ready,pending,done,visible,notice,panel,complete,tip,text.c_str());
}
template<class Probe> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):256;
    for (trial=0;trial<count;++trial) {
        draws=0;
        std::printf("%u",trial);
        if (trial%4==1 || trial%4==2) {
            Probe probe;
            probe.BindLoading();
            probe.Eval(std::string("UIShowLoadingScreen('")+Path()+"')");
            probe.Show();
            probe.Eval("UILoadingScreenPushToFront(); assert(not UIGetTransitionToGame())");
            bool immediate=trial&16;
            bool direct=trial&32;
            if (direct) probe.DirectComplete(immediate);
            else {
                if (immediate) probe.Eval("assert(UILoadingAllowPlayerReady(true,44)==44)");
                else probe.Eval("assert(UILoadingAllowPlayerReady(false)==false)");
                probe.Eval("UILoadingScreenLoadComplete()");
            }
            probe.Show();
            if (!immediate) {
                probe.Eval("assert(not UIGetTransitionToGame())");
                probe.Press(trial&64,true);
                probe.Show();
                probe.Eval("assert(UILoadingAllowPlayerReady(true))");
                probe.Press(trial&64,true);
            }
            probe.Eval("assert(UIGetTransitionToGame()==true)");
            probe.Show();
            probe.Tick(.125f);
            probe.Eval("assert(UIGetTransitionToGame()==true)");
            probe.Show();
            draws=0;
        }
        {
            Probe probe;
            probe.Initialize();
            probe.Show();
            probe.Raise();
            probe.Exit(trial%6);
            probe.Activate(true);
            probe.SelectPlayer();
            probe.Tick(.125f);
            probe.Show();
            probe.Tick(.25f);
            probe.Tick(.25f);
            probe.Show();
            probe.Press(false,false);
            probe.SetEnabled(trial&16);
            probe.SetReady(false);
            probe.SetReady(true);
            probe.Press(false,false);
            probe.Show();
            probe.SetEnabled(true);
            probe.Show();
            if (trial&32) {
                probe.Press(trial&64,true);
                probe.Show();
                probe.Tick(.5f);
            } else {
                probe.Activate(false);
                probe.Shutdown();
            }
            probe.Show();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace loadscreen
