#pragma once
#include "skirmishdraw_fixture.h"

namespace skirmishdropdowns {
using mainmenu::U;
using mainmenu::Check;
using skirmishdraw::script;
enum Action { AI,Team,Color,Faction };
enum Id { Panel,Down,Up,Other,NameList,Source,Swatch,Count=Swatch+5 };
struct Trial {
    U i;
    U Mix() const { return i*2654435769u; }
    Action Choice() const { return Action(i%4); }
    bool Host() const { return i&4; }
    U Seat() const { return (i>>3)%4; }
    bool CustomVisible() const { return (Mix()>>29)&1; }
    bool Has(U j) const { return ((Mix()>>(j*2))%11)!=0; }
    bool Visible(U j) const { return (Mix()>>(6+j))&1; }
    U Width() const { return 250+(Mix()>>10)%960; }
    U Height() const { return 340+(Mix()>>12)%640; }
    U Left(U j) const { return j==Source?(Mix()>>11)%Width():18; }
    U Right(U j) const { return Left(j)+(j==Source?45:210); }
    U Top(U j) const { return j==Source?(Mix()>>18)%Height():7; }
    U Bottom(U j) const { return Top(j)+(j==Source?32:140); }
    U Key() const { return i%13?1:2; }
    bool Occupied(U j) const { return !j || (Mix()>>(17+j))%5!=0; }
    bool Human(U j) const { return !j || (Mix()>>(12+j))&1; }
    bool Observer(U j) const { return (Mix()>>(21+j))%5==0; }
    U Race(U j) const { return ((Mix()>>14)+j)%3; }
    U Owner() const { return 19+(Mix()>>20)%4; }
    std::string Argument() const {
        return std::string((i&128)?"000000000000000":"")+std::to_string(Seat()+1);
    }
    std::string Name(U j) const {
        constexpr const char* fields[]{"name","team","color","faction"};
        std::string field=fields[Choice()];
        switch (j) {
        case Panel: return "g_"+field+"_dropdown";
        case Down: return "p"+Argument()+"_"+field+"_downarrow";
        case Up: return "p"+Argument()+"_"+field+"_uparrow";
        case Other: return "g_mapsel_dropdown";
        case NameList: return "lb_name_dropdown";
        case Source: return "source";
        default: return "color_dropdown_"+std::to_string(j-Swatch+1);
        }
    }
};
inline Trial trial{};
inline void Show(U id,bool panel) { std::printf(" select%u/%d",id,int(panel)); }
inline void Custom(int seat) { std::printf(" custom%d",seat); }
inline std::string Localize(const char* table,const char* key) {
    Check(!std::strcmp(table,"skirmish_menu") && !std::strcmp(key,"player_remove"));
    return "Remove";
}
inline void State(bool result,U visible,int number,U left,U top,U right,U bottom,
                  U current,int selected,U first) {
    std::printf(" |%d/%x/%d/%d/%d/%d/%d/%u/%d/%u",int(result),visible,number,
                int(left),int(top),int(right),int(bottom),current,selected,first);
}
inline void Field(const char* text) { std::printf(" [%s]",text); }
template<class T> int Run(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):4096;
    for (U i=0;i<count;++i) {
        trial={i};
        std::printf("%u",i);
        T engine;
        engine.Toggle();
        std::printf("\n");
    }
    return 0;
}
} // namespace skirmishdropdowns
