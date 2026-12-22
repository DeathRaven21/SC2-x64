#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char start[]=R"(
m=moho.movie_methods
c=moho.control_methods
a={OnInit=function(self) emit('i') end,
   OnFrame=function(self,dt) emit('f'..dt) if halt then m.Stop(self) end end,
   OnFinished=function(self) emit('F') end,
   OnStopped=function(self) emit('S') end,
   OnSubtitle=function(self,text) emit('['..text..']') end}
assert(m[1]==c and InternalCreateMovie(a,root)==a)
assert(c.GetName(a)=='Movie' and c.GetParent(a)==root)
assert(a.MovieWidth()==0 and a.MovieHeight()==0 and not c.NeedsFrameUpdate(a))
assert(not m.IsLoaded(a) and m.Stop(a)==a)
box(a,-10.25,7.5,24.125,21.5,0)
)";
struct Sample {
    U n;
    bool finished=false;
    std::string subtitle;
    explicit Sample(U value):n(value) {}
    bool Open(const char* name,bool arg1,int a,int b) {
        Check(arg1 && a==-1 && b==-1);
        std::printf(" O%s",name);
        return std::strcmp(name,"fail")!=0;
    }
    bool Loaded() const { std::printf(" L");return bool(n&1); }
    bool Finished() const { std::printf(" ?");return finished; }
    int Width() const { std::printf(" W");return int(n%37)-2; }
    int Height() const { std::printf(" H");return (n&4)?16777219:int(n%11); }
    int Frames() const { std::printf(" N");return (n&8)?16777217:int(n)-5; }
    float Rate() const { std::printf(" R");return float(n)*.125f-3.f; }
    void Pause(bool value) { std::printf(" P%d",value); }
    void Play(int pos) { Check(!pos);std::printf(" A"); }
    void Update(bool value) { Check(value);std::printf(" U"); }
    const std::string& Title() const { std::printf(" T");return subtitle; }
    static void Created() { std::printf(" +"); }
    static void Released() { std::printf(" -"); }
    static void Restart() { std::printf(" *"); }
    static void Stop() { std::printf(" X"); }
    static void Plane(U i) { std::printf(" %u",i); }
};
inline void Trace(bool owns,bool plays,bool loop,bool stopped,bool paused,bool needs) {
    std::printf(" %d%d%d%d%d%d",owns,plays,loop,stopped,paused,needs);
}
template<class Driver> int Cases(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):256;
    for (U n=0;n<count;++n) {
        std::printf("%u",n);
        Driver d(n);
        d.Run(start);
        d.Inspect();
        d.Frame();
        d.Pause(true);
        d.Direct(false);
        d.Frame();
        d.Draw();
        d.Disabled(true);
        d.Run("assert(not m.InternalSet(a,'ignored'))");
        d.Disabled(false);
        d.Run("assert(not m.InternalSet(a,'fail'))");
        d.Inspect();
        d.Run("assert(m.InternalSet(a,'scene.usm')) "
              "assert(c.GetName(a)=='Movie filename = scene.usm') "
              "emit(a.MovieWidth()..'x'..a.MovieHeight()) "
              "emit(m.IsLoaded(a) and '+' or '-') "
              "emit(m.GetNumFrames(a)..'/'..m.GetFrameRate(a))");
        d.Direct(true);
        d.Draw();
        d.data.subtitle="a";
        d.Frame();
        d.Frame();
        d.Pause(true);
        if (n&2) d.Pause(true);
        d.data.subtitle="longer than the inline string";
        d.Frame();
        d.Draw();
        d.Pause(false);
        d.Frame();
        d.data.subtitle.clear();
        d.Frame();
        d.Disabled(true);
        d.Run("assert(not m.InternalSet(a,'skipped'))");
        d.Disabled(false);
        d.Run("assert(m.InternalSet(a,'replacement'))");
        d.Inspect();
        d.data.finished=true;
        d.Run("assert(m.Loop(a,true)==a)");
        d.Frame();
        d.Run("assert(m.Loop(a,false)==a)");
        d.Frame();
        d.Draw();
        d.data.finished=false;
        d.Run("assert(m.Play(a)==a)");
        if (n&16) d.Run("halt=true");
        else d.Run("assert(m.Stop(a)==a)");
        d.Frame();
        d.Pause(true);
        d.Draw();
        d.Run("halt=false m.Play(a)");
        if ((n%7)==0) d.Dump();
        d.Run("assert(not m.InternalSet(a,'fail'))");
        d.Frame();
        if ((n%7)==0) d.Dump();
        d.Temporary();
        std::printf(" %s\n",d.Result().c_str());
    }
    return 0;
}
} // namespace mauitest
