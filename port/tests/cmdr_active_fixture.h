#pragma once
#include "cmdr_fixture.h"


namespace cmdr {
constexpr auto actorScript="actor={clears=0,OnAttackerSetDesiredTarget=function(self,target) "
                           "if target==nil then self.clears=self.clears+1 end end}";
struct Battle {
    int n;
    int Mode() const { return n%48; }
    int Cycle() const { return n/48; }
    Scenario Job() const {
        int kind=16;
        switch (Mode()) {
        case 0: case 12: case 41: case 42: kind=4; break;
        case 1: kind=20;break;
        case 2: kind=17;break;
        }
        return {Cycle()*24+kind};
    }
    U Faction() const {
        if (Mode()==9 || Mode()==10 || Mode()==11) return 2;
        if (Mode()>=4 && Mode()<=8) return Cycle()%3;
        return Cycle()%4;
    }
    const char* Research(int i) const {
        const char* names[][4]={{"UCA_HUNKER","UCA_OVERCHARGE","UCA_ESCAPEPOD",""},
                                {"CCA_HUNKER","CCA_OVERCHARGE","CCA_ESCAPEPOD",""},
                                {"ICA_HUNKER","ICA_OVERCHARGE","ICA_ESCAPEPOD","ICP_ROGUENANITES"},
                                {"","","",""}};
        return names[Faction()][i];
    }
    bool Unlocked(int i) const {
        if (i==1) return Mode()!=19 && Mode()!=24 && Mode()!=31 && Mode()!=38;
        return Mode()!=32 && Mode()!=47;
    }
    const char* Ability(int i) const {
        static constexpr const char* keys[]={"acu_hunker","overcharge","escapepod","roguenanites"};
        return keys[i];
    }
    bool Enabled(int i) const { return !((Mode()==11 && i==3) || (Mode()==27 && i==1)); }
    float Energy(int i) const { return i==1 && Mode()==28 ? 101.f : i==1 && Mode()==29 ? 100.f:10.f; }
    bool Again() const {
        switch (Mode()) {
        case 4: case 8: case 16: case 18: case 19: case 21: case 27: case 28:
        case 33: case 34: case 37: case 38: case 41: case 47: return true;
        default: return false;
        }
    }
    bool Removed() const { return Mode()==3; }
    bool Busy() const { return Mode()==4 || Mode()==5 || Mode()==7 || Mode()==25; }
    bool Returning() const { return Mode()>=13 && Mode()<=18; }
    bool Current() const { return Mode()==5 || Mode()==21 || Mode()==22 || Mode()==23 || Mode()==25; }
    int State() const {
        switch (Mode()) {
        case 5: case 7: case 8:return 45;
        case 33:return 20;
        case 34:return 46;
        default:return -1;
        }
    }
    float Health() const {
        switch (Mode()) {
        case 5:return 14;
        case 6: case 32:return 29;
        case 7:return 15;
        case 8:return 30;
        case 12:case 13:case 14:case 15:case 16:case 17:case 18:return 69;
        case 22:case 26:return 45;
        case 35:return 70;
        default:return 90;
        }
    }
    int Threat() const {
        switch (Mode()) {
        case 6: case 26: case 31: return 15;
        case 7: return 5;
        case 8: return 6;
        case 19:return 26;
        case 20:return 61;
        case 24:return 25;
        case 30:return 50;
        case 32:return 16;
        case 36:return 49;
        case 38:return 14;
        case 39:return 60;
        default:return 2;
        }
    }
    int Land() const { return Mode()==37?4:5; }
    U Caps() const {
        U value=~0u;
        if (Mode()==14) value&=~0x01000000u;
        if (Mode()==17 || Mode()==40) value&=~0x01001000u;
        return value;
    }
    float Range() const { return Mode()==16 ? 45.f:Mode()==44 ? 401.f:1024.f; }
    bool Target() const { return (Mode()>=26 && Mode()<=31) || (Mode()>=36 && Mode()<=40) || Mode()>=43; }
    float HomeDistance() const {
        switch (Mode()) {
        case 12: case 19: case 20: case 24: case 35: case 39: return 36;
        case 13: case 14: case 15: case 16: case 17:return 45;
        case 18:return 96;
        case 25: return 126;
        case 41:return 126;
        case 42:return 125;
        case 46:return 74;
        default:return 0;
        }
    }
    Point Position() const { return {8+HomeDistance(),2,8}; }
    Point Goal() const {
        auto p=Position();
        if (Mode()==23) p.x+=95;
        else if (Mode()==43) p.x+=20;
        else if (Mode()==44) p.x+=21;
        else if (Mode()==45) p.x+=95;
        else if (Mode()==46) p.x+=55;
        else p.x+=24;
        return p;
    }
};
template<class Driver> int ActiveCases(int n) {
    for (int i=0;i<n;++i) {
        Battle s{i};
        Driver d(s);
        std::printf("case %d\n",i);
        d.Begin();
        d.Tick();
        if (s.Again()) {
            d.Next();
            d.Tick();
        }
        d.Close();
        d.Report();
        std::puts("");
    }
    return 0;
}
} // namespace cmdr
