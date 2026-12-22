#pragma once
#include "mainmenu_fixture.h"
#include <array>

namespace boardmenu {
using mainmenu::Check;
using mainmenu::U;
constexpr int Title=0,FirstButton=1,Wheel=4,Background=5,Start=17,Count=221;
inline std::array<std::string,Count> names;
inline int slots[36][10];
inline void Names() {
    names[Title]="label_type";
    names[FirstButton]="btn_mpskill";
    names[FirstButton+1]="btn_mpwins";
    names[FirstButton+2]="btn_spcampaign";
    names[Wheel]="rs_menu_wheel";
    const char* format[][9]={
        {"g_mps","label_mps_rank","label_mps_gamertag","label_mps_totalgames",nullptr,nullptr,
         "label_mps_trueskill",nullptr,nullptr},
        {"g_mpw","label_mpw_rank","label_mpw_gamertag","label_mpw_totalgames","label_mpw_wins",
         "label_mpw_totalscore",nullptr,nullptr,nullptr},
        {"g_spc","label_spc_rank","label_spc_gamertag",nullptr,nullptr,"label_spc_totalscore",
         nullptr,"label_spc_opscorehigh","label_spc_opscoreavg"}
    };
    int index=Start;
    for (int r=0;r<36;++r) {
        auto suffix=std::to_string(1+r%12);
        for (int c=0;c<9;++c) if (const char* prefix=format[r/12][c]) {
            slots[r][c]=index;
            names[index++]=std::string(prefix)+"_p"+suffix;
        }
        int background=Background+r%12;
        slots[r][9]=background;
        names[background]="btn_listbg_"+suffix;
    }
    Check(index==Count);
}
struct Trial {
    U i;
    bool Controller() const { return i%31!=0; }
    bool Has(int j) const {
        if (j<Wheel) return j!=Title || i%37!=0;
        if (j==Wheel) return i%7!=0;
        return !(i&8) || (j+int(i))%7!=0;
    }
    int Max() const { return int(i*7%47)-1; }
    int First() const { return int(i%9); }
    int Selected() const { return int(i*11%13)-1; }
};
inline Trial trial;
inline std::string Lookup(const char* table,const char* key) { return std::string(table)+"/"+key; }
inline void Sound(const char* cue) { std::printf(" snd[%s]",cue); }
inline void Frame(bool live,bool start) { std::printf(" %s%c",live?"live":"board",start?'+':'-'); }
inline void State(int first,int selected,int page,int total,int category,
                  int a,int b,int c,int filter,U flags,U buttons,const std::string& text) {
    std::printf(" %d:%d:%d:%d %d/%d/%d/%d/%d %x:%x[%s]",
                first,selected,page,total,category,a,b,c,filter,flags,buttons,text.c_str());
}
template<class Probe> void Sequence(Probe& p) {
    p.Show();
    p.Init();
    p.Show();
    if (!trial.Controller()) return;
    p.Rows();
    p.PrepareScroll();
    for (int i=0;i<7;++i) {
        const int values[]{-32768,-0x1eaa,-0x1ea9,0,0x1ea9,0x1eaa,32767};
        p.Analog(i==0?2:1,values[i],0);
        p.Show();
    }
    p.Scroll(trial.i%2!=0);
    int type=trial.i%3;
    p.Select(type,false);
    p.SetOption(0,trial.i/3%2,false);
    p.SetOption(1,trial.i/3%7,false);
    p.SetOption(2,trial.i/3%3,false);
    p.Show();
    p.Button(15,3);
    p.Button(16,2);
    p.Button(16,4);
    p.Button(16,5);
    int axis=trial.i&1?3:4;
    p.Analog(axis,0,200);
    p.Show();
    switch (trial.i/3%9) {
    case 0: p.Step(-1); break;
    case 1: p.Step(1); break;
    case 2: p.Button(16,6); break;
    case 3: p.Button(16,7); break;
    case 4: p.Select((type+1)%3,true); break;
    case 5: p.SetOption(type,3,true); break;
    case 6: p.Refresh(); break;
    case 7: p.Filter(); break;
    case 8: p.Analog(axis,0,201); break;
    }
    p.Show();
    p.Button(16,2);
    p.Analog(axis,0,255);
    p.Select((type+2)%3,false);
    p.SetOption(type,0,false);
    p.Refresh();
    p.Update();
    p.Show();
    if (!(trial.i&64)) {
        p.Pump();
        p.Update();
        p.Update();
        p.Analog(axis,0,50);
        p.Show();
        p.Analog(axis,0,49);
        p.Show();
        if (trial.i%5==0) p.Filter();
    }
    if (trial.i&2) p.Button(16,3);
    else p.Close();
    p.Show();
}
template<class Probe> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    Names();
    for (U i=0;i<n;++i) {
        trial.i=i;
        std::printf("%u",i);
        {
            Probe p;
            Sequence(p);
            p.Stop();
        }
        std::putchar('\n');
    }
    return 0;
}
} // namespace boardmenu