#pragma once
#include <string>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace frontlife {
using U=unsigned;
inline U trial;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"frontend lifecycle %u %d\n",trial,line);std::abort(); }
}
inline bool Controller() { return trial&1; }
inline bool Loading() { return trial&2; }
inline bool Movie() { return trial&4; }
inline bool Available() { return trial&8; }
inline bool Lights() { return trial&16; }
inline bool Maps() { return trial&32; }
inline bool Settings() { return trial%5!=0; }
inline bool HasMusic() { return trial%7>1; }
inline bool MoviePath() { return trial%9>1; }
inline bool ProfileChange() { return trial&64; }
inline bool NetworkLost() { return trial&128; }
inline bool InitialDLC() { return trial&256; }
inline bool InFront() { return trial%17!=0; }
inline bool MainOpen() { return trial%11==1; }
inline bool Current() { return trial%13<5; }
inline bool Profile() { return trial%13>1; }
inline bool HasOptions() { return trial%7!=2; }
inline bool OptionsOpen() { return trial%5==3; }
inline std::string Preferences() {
    const char* values[]{"nil","true","false","0","'off'","1"};
    return std::string("{current=1,profiles={{options={DLCEnabled=")+values[(trial/4)%6]+"}}}}";
}
inline std::string Script() {
    std::string result="local user="+std::string(Profile()?"true":"false")+"\n";
    if (Settings()) {
        result+="local settings={music={main_menu='fixture/music',loading='fixture/loading'}";
        if (MoviePath()) result+=trial%19==2?",bg_movie='fail'":",bg_movie='fixture/menu.usm'";
        result+="}\n";
    } else result+="local settings=nil\n";
    return result+R"lua(
created=0
function import(path)
    if path=='/lua/ui/loading_tips.lua' then return {loading_settings={tip_refresh_seconds=1}} end
    if path=='/lua/user/prefs.lua' then
        return {ProfilesExist=function() return user end,
                CreateProfile=function(name)
                   assert(name=='Default')
                   user=true
                   created=created+1
                end}
    end
    assert(path=='/lua/ui/frontendsettings.lua')
    return {frontend_settings=settings}
end
)lua";
}
inline void Init(int index) { std::printf(" i%d",index); }
inline void Activate(int index,bool show) { std::printf(" a%d.%d",index,show); }
inline void Shutdown(int index) { std::printf(" x%d",index); }
inline void Remove(const char* alias) { std::printf(" -%s",alias); }
inline void Drop(const char* name) { std::printf(" ~%s",name); }
inline void Sound(const char* name) { std::printf(" snd%s",name); }
inline void Stop(bool value) { std::printf(" stop%d",value); }
inline void Reverb(const char* name) { std::printf(" r%s",name); }
inline void Command(const char* name) { std::printf(" cmd%s",name); }
inline void Load(bool value,bool input) { std::printf(" d%d.%d",value,input); }
inline std::string Lookup(const char* group,const char* key) {
    return std::string(group?group:"global")+"."+key;
}
inline void Warning(const char* text,const char* label,bool pause) {
    std::printf(" [%s:%s:%d]",text,label,pause);
}
inline void Mark(const std::string& key) { std::printf(" %s",key.c_str()); }
inline void Save(bool first,bool second) { std::printf(" save%d.%d",first,second); }
inline void Color(U mask,U value) { std::printf(" led%x.%x",mask,value); }
inline void UpdateLights() { std::printf(" update"); }
inline void Transfer() { std::printf(" move"); }
inline void MapsChanged() { std::printf(" maps"); }
inline void Inspect(bool active,bool main,bool movie,bool rings,bool enabled,bool input,bool changed,
                    bool focused,bool attached,bool sound,bool profile,bool network,U color,U target) {
    std::printf(" [%d%d%d%d%d%d%d%d%d%d%d%d.%x.%x]",active,main,movie,rings,enabled,input,
                changed,focused,attached,sound,profile,network,color,target);
}
template<class Probe> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):256;
    for (trial=0;trial<count;++trial) {
        std::printf("%u",trial);
        {
            Probe probe;
            probe.Initialize();
            probe.Show();
            probe.Exit(trial%3+3);
            probe.Show();
            probe.End();
            probe.Show();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace frontlife
