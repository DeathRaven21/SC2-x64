#pragma once
#include "campaignmenu_fixture.h"
#include <vector>

namespace campaigndisplay {
using campaignmenu::U;
using campaignmenu::Check;
inline constexpr const char* names[]{"label_difficulty","label_x_context","medal_1","medal_2","medal_3",
                                     "medal_4","medal_5","progress_sc2_ca_u01",
                                     "progress_long_campaign_example","progress_x"};
constexpr int Count=int(sizeof(names)/sizeof(*names));
inline constexpr const char* operations[]{"SC2_CA_U01","Long_Campaign_Example","X"};
inline constexpr auto setup=R"(
function setup(i)
    local m=i%17
    local high=math.floor(i/3)%9-2
    profile={profiles={}}
    for j=0,3 do
        local u={campaign={UEF={},Cybran={}}}
        profile.profiles[j]=u
        for _,f in ipairs({'UEF','Cybran'}) do
            for _,o in ipairs({'SC2_CA_U01','Long_Campaign_Example','X'}) do
                local op={}
                u.campaign[f][o]=op
                for d=0,4 do
                    local score=high+j+d-2
                    if f=='UEF' then score=score+1 end
                    if o=='X' then score=score-3 end
                    if o=='Long_Campaign_Example' then score=score-2 end
                    if m==7 then score=score+0.75 end
                    if m==8 then score=tostring(score) end
                    op[d]={ScoreSummary={HighMedals=score}}
                    if m==1 then op[d].ScoreSummary=nil end
                    if m==2 then op[d].ScoreSummary={} end
                end
                if m==3 then u.campaign[f][o]=nil end
            end
            if m==4 then u.campaign[f]=nil end
        end
        if m==5 then u.campaign=nil end
    end
    if m==6 then profile=nil end
end
)";
struct Case {
    U i;
    bool Controller() const { return i&1; }
    int Current() const { return int((i/5)%4); }
    int Level() const { return int((i/2)%5); }
    const char* Faction() const { return i&32?"UEF":"Cybran"; }
    int Operation() const { return (i/7)%3; }
    bool Has(int j) const { return (i+3*j)%11!=0 && (i%31)!=0; }
    std::string Script() const { return "setup("+std::to_string(i)+")"; }
};
inline std::string Lookup(const char* table,const char* key) {
    std::printf(" lookup(%s.%s)",table,key);
    return std::string("localized ")+key+" ";
}
inline void Label(const char* name,const char* value) { std::printf(" %s=[%s]",name,value); }
inline void Image(const char* name,const char* value) { std::printf(" %s(%s)",name,value); }
inline void Profile(const char* key) { std::printf(" pref(%s)",key); }
inline void Current(const char* key,int value) { std::printf(" current(%s,%d)",key,value); }
template<class Probe> int Run(int argc,char** argv) {
    const int count=argc>1?std::atoi(argv[1]):512;
    Probe p;
    for (int i=0;i<count;++i) {
        p.Test(Case{U(i)});
        std::puts("");
    }
    return 0;
}
} // namespace campaigndisplay