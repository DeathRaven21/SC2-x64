#pragma once
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace postgame {
using U=unsigned;
inline U Raw(float f) { U i; std::memcpy(&i,&f,4); return i; }
inline constexpr const char* counters[]={
    "Units_History","Enemies_Killed","Enemies_Experimentals_Destroyed","Units_Killed",
    "Enemies_Commanders_Destroyed","Economy_TotalProduced_Mass","Economy_TotalConsumed_Mass",
    "Economy_TotalConsumed_Energy","Economy_TotalProduced_Energy","Economy_Reclaimed_Mass",
    "Economy_Research_Learned_Count","Economy_Research_Units_Unlocked",
    "Economy_TotalProduced_Research","Experience_Earned",
};
struct Input {
    U n,players,survivor,local;
    explicit Input(U i) : n(i),players(2+i%7),survivor((i/3)%players),local((i/7)%players) {}
    U Side(U i) const { return (n&2)?(i+1)%2:i; }
    bool Enemy(U i,U target) const { return Side(i)!=Side(target); }
    U Faction(U i) const { return (n+i)%4; }
    bool Defeated(U i) const { return i!=survivor && ((n&4)||Enemy(i,survivor)); }
    int Team(U i) const { return n&8?-1:int(Side(i)+1); }
    std::string Name(U i) const { return "name"+std::to_string(i); }
    float Value(U i,U k) const {
        U seed=n*747796405u+i*2891336453u+k*277803737u;
        seed=(seed^(seed>>17))*0x134d0817u;
        if ((n&16) && (k%3)==0) seed=k*131u;
        return (seed%40000u)*.25f;
    }
    float Score(U i) const {
        return (n%11==1 ? 0.f : n%11==2 ? -73.75f : Value(i,15)+1.25f);
    }
    std::string Script() const {
        std::string s;
        for (U i=0;i<players;++i) {
            auto str=std::to_string(i);
            if (n%13==8) { s+="army"+str+"={}\n";continue; }
            s+="army"+str+"={points="+std::to_string(Score(i))+
               ", CalculateScore=function(self) return self.points end}\n";
        }
        return s;
    }
};
struct Row {
    std::string name,team,score,faction;
    U fraction=0;
    std::string values[14];
    U best=0;
};
struct Result {
    U won=0;
    Row winners[8],losers[8],players[8];
    std::string keys[14];
    void Print() const {
        std::printf("%u",won);
        for (auto& k:keys) std::printf("|%s",k.c_str());
        for (auto list:{winners,losers}) {
            std::printf("\nside");
            for (int i=0;i<8 && !list[i].name.empty();++i) {
                const auto& row=list[i];
                std::printf("|%s,%s,%s,%x",row.name.c_str(),row.team.c_str(),row.score.c_str(),row.fraction);
            }
        }
        for (const auto& row:players) if (!row.name.empty()) {
            std::printf("\n%s,%s,%s,%x",row.name.c_str(),row.team.c_str(),row.faction.c_str(),row.best);
            for (const auto& value:row.values) std::printf("|%s",value.c_str());
        }
        std::putchar('\n');
    }
};
template<class Player>
int Run(int argc,char** argv) {
    Player p;
    int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) p.Show(Input(unsigned(i))).Print();
    return 0;
}
} // namespace postgame
