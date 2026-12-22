#pragma once
#include "stretchcursor_fixture.h"

namespace stretchcursor {
inline constexpr const char* query=R"(
function ask()
 local f=StretchCursorHasEnemyTarget
 local x=f()
 local z=f(true,'marker')
 return type(x)..'/'..type(z)..'/'..tostring(x==f)..'/'..tostring(z=='marker')
end
)";
inline void Metadata(const char* name,const char* category,const char* help) {
    std::printf("%s %s %s\n",name,category,help);
}
struct HitTrial {
    U i;
    bool Pad() const { return i%11!=0; }
    // Centering a live owned unit assumes the local player has an army.
    // Observer samples can still query the weak target with the panel hidden.
    bool Visible() const { return i%13!=0 && Focus()!=~0u; }
    bool Enabled() const { return i%17!=0; }
    bool Restrict() const { return i&1; }
    bool Overlay() const { return i&2; }
    bool Fading() const { return i%7==0; }
    bool Foreground() const { return i%19!=0; }
    bool Group() const { return !(i&4); }
    bool Checked() const { return i&8; }
    bool Expired() const { return i&16; }
    U Focus() const { return i%23?0:~0u; }
    U Owner() const { return i%29?(i/32)&1u:255; }
    U Target() const { return i%31?0:3; }
    U Selection() const { return i%3?0:(i>>7)&7u; }
    U A() const { return i&7; }
    U B() const { return i>>3&7; }
    U Width() const { return 900+(i%203); }
    U Height() const { return 620+(i%103); }
    int X() const { return int(i%67)-18; }
    int Y() const { return int(i%85)-31; }
    int Offset() const { return int(i%5)*25; }
    int CursorW() const { return int(i%97)-14; }
    int CursorH() const { return int(i%63)-12; }
};
inline void Event(U type,float x,float y,U keys,U button) {
    Check(type==22 && x==-1 && y==-1 && keys==0 && button==14);
    events+='C';
}
inline void Trace(bool hasTarget,bool enemy,bool overlay,bool enemyTarget,bool visible,bool tiled,
                  int x,int y,int right,int bottom,int hover,const char* dash) {
    char texture='-';
    if (dash && *dash) {
        if (!std::strcmp(dash,"/textures/ui/common/360/sd/ingame/stretch_cursor/stretch_dash.dds"))
            texture='N';
        else if (!std::strcmp(dash,"/textures/ui/common/360/sd/ingame/stretch_cursor/stretch_dash_enemy.dds"))
            texture='E';
        else Check(false);
    }
    std::printf(" %d%d%d%d%d%d%c:%d,%d,%d,%d,%d",hasTarget,enemy,overlay,enemyTarget,
                visible,tiled,texture,x,y,right,bottom,hover);
}
template<class T> int Hits(int argc,char** argv) {
    unsigned n=argc>1?unsigned(std::atoi(argv[1])):4096;
    T test;
    for (unsigned i=0;i<n;++i) {
        events.clear();
        HitTrial t{i};
        test.Begin(t);
        std::printf("%u %d",i,int(test.Compare(t)));
        auto set=[&](U id) { std::printf(" %d",int(test.Set(id)));test.Record(); };
        test.Center();
        test.Record();
        set(t.Target());
        test.Switch();
        set(t.Target());
        test.Lua();
        test.Position(t.X(),t.Y());
        test.Record();
        test.Lua();
        test.Activate();
        test.Position(t.X()+95,t.Y());
        test.Record();
        test.Activate();
        test.Clear();
        test.Activate();
        test.Reset();
        test.Record();
        set(1);
        test.Expire(1);
        test.Record();
        set(3);
        test.End();
        std::printf(" %s\n",events.c_str());
    }
    return 0;
}
} // namespace stretchcursor
