#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace campaignstate {
using U=std::uint32_t;
inline void Check(bool pass,int line=__builtin_LINE()) {
    if (!pass) { std::fprintf(stderr,"campaign state at %d\n",line);std::abort(); }
}
inline constexpr char Name[]="ui_CampaignUnlock";
inline constexpr char info[]=R"(
    info={
        UEF={pc='keyboard layout',gamepad='pad layout'},
        Cybran={pc='mouse'},
        Illuminate={gamepad='controller'},
        Tutorial={pc='',gamepad='tutorial on controller'},
        Other=setmetatable({},{__index=function() return 'inherited' end})
    }
)";
inline void Movie(const char* path) { std::printf(" [%s]",path); }
struct Trial {
    U i;
    const char* Faction() const {
        constexpr const char* names[]{"UEF","Illuminate","Cybran","Tutorial","Other","uef","UEF ","Tutorial"};
        return names[i%8];
    }
    const char* Option() const {
        constexpr const char* flags[]{"/unlock_campaigns","/UNLOCK_CAMPAIGNS","/unlock_campaign","-unlock_campaigns","other"};
        return flags[i%5];
    }
    std::vector<std::string> Completed() const {
        std::vector<std::string> done;
        if (i%11==0) return done;
        const char* codes[]{"U","I","C","TUT_",""};
        for (U k=0;k<5;++k) {
            std::string prefix=std::string("SC2_CA_")+codes[k];
            int n=(i*(2*k+3)+k)%17;
            if (i%13==0) done.push_back("extra"+prefix+"16");
            else if (i%13==1) done.push_back(prefix+"-3");
            else {
                done.push_back(prefix+std::to_string(n));
                done.push_back(prefix+"03");
                if (i%3) done.push_back(prefix+"  +"+std::to_string(i%19)+"_post");
            }
        }
        return done;
    }
    template<class Put> void Sounds(Put put) const {
        if (!(i%2)) put("select","frontend_select");
        if (i%3) put("launch","a long campaign launch sound");
        if (i%4) put("","silent");
        put("Select","different case");
    }
};
template<class Host> int Run(int argc,char** argv) {
    Host host;
    const int count=argc>1?std::atoi(argv[1]):1024;
    for (int i=0;i<count;++i) {
        Trial t{U(i)};
        const char* args[]{"/unlock_campaigns","/foo",t.Option(),"/bar"};
        host.Begin(args,i%7?4:2);
        host.Init(t);
        host.Next();
        host.Prev();
        host.ForceIndex(0);
        host.Prev();
        host.Next();
        host.ForceIndex(int(t.i%22)-2);
        host.Next();
        host.Prev();
        for (int n=0;n<4;++n) host.Cycle();
        for (const auto* name:{"launch","select","Select","","missing"}) {
            const auto* cue=host.Sound(name);
            std::printf(" [%s]",cue?cue:"<nil>");
        }
        const char* name=t.i%8==5?"UEF":t.i%8==6?"Other":t.Faction();
        host.Field(name,false);host.Field(name,true);
        host.Preload();
        host.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace campaignstate
