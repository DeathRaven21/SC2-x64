#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <limits>

namespace scenemovie {
using U=std::uint32_t;
inline void Check(bool ok,int line=__builtin_LINE()) {
    if (!ok) { std::fprintf(stderr,"scene movie at %d\n",line);std::abort(); }
}
inline U Bits(float v) { U u;std::memcpy(&u,&v,4);return u; }
struct Sample {
    U n;
    bool finished=false;
    std::string subtitle;
    explicit Sample(U value):n(value) {}
    const char* Path() const { return n%3==0?nullptr:n%3==1?"intro.usm":"/movies/scene_preview_long.usm"; }
    int Left() const { return int(n%53)-40; }
    int Right() const { return Left()+int((n*29)%1537)+11; }
    int Top() const { return int(n%27)+1; }
    int Bottom() const { return Top()+int((n*11)%859)+17; }
    float Opacity() const {
        if (n%71==9) return std::numeric_limits<float>::quiet_NaN();
        if (n%71==10) return std::numeric_limits<float>::infinity();
        if (n%71==11) return -1.f;
        return float(n%41)*.03125f;
    }
    float Rotation() const { return n&4?(n&8?.25f:-.75f):0.f; }
    int Audio() const { return int(n%5)-1; }
    int Subtitle() const { return int(n%3)+2; }
    bool Label() const { return n&1; }
    bool Open(const char* name,bool stream,int a,int b) {
        std::printf(" open(%s,%u,%d,%d)",name,unsigned(stream),a,b);
        return std::strcmp(name,"fail")!=0;
    }
    bool Finished() const { std::printf(" ?");return finished; }
    int Width() const { std::printf(" W");return int(n%31)*41+21; }
    int Height() const { std::printf(" H");return int(n%37)*23+13; }
    void Pause(bool value) { std::printf(" P%d",value); }
    void Play(int pos) { std::printf(" A%d",pos); }
    void Update(bool value) { Check(value);std::printf(" U"); }
    const std::string& Title() const { std::printf(" T");return subtitle; }
    static void Created() { std::printf(" +"); }
    static void Released() { std::printf(" -"); }
    static void Restart() { std::printf(" *"); }
    static void Stop() { std::printf(" X"); }
    static void Plane(U i) { std::printf(" %u",i); }
};
inline void Inspect(bool owns,bool playing,bool loop,bool suspended,const char* path,
                    int x0,int x1,int y0,int y1,float opacity,float angle,const char* label) {
    std::printf(" %d%d%d%d[%s](%d,%d,%d,%d,%x,%x){%s}",owns,playing,loop,suspended,path,
                x0,x1,y0,y1,Bits(opacity),Bits(angle),label);
}
template<class Probe> int Run(int argc,char** argv) {
    const U count=argc>1?U(std::atoi(argv[1])):512;
    for (U n=0;n<count;++n) {
        std::printf("%u",n);
        {
            Probe p(n);
            p.Inspect();
            p.Play();p.Stop();p.Update();
            Check(p.Open("example/preview_movie.usm",true,n&16));
            p.Inspect();
            p.Play();p.Draw();
            p.data.subtitle="intro";
            p.Update();p.Update();p.Inspect();
            p.Pause(true);p.Pause(false);
            p.Suspend(true);p.Update();p.Inspect();
            p.Suspend(false);p.Suspend(false);
            p.data.subtitle="an extended subtitle with punctuation!";
            p.Update();p.Inspect();
            p.data.finished=true;
            p.Update();p.Inspect();
            p.Stop();p.Inspect();
            Check(p.Open("two",false,true));
            p.Play();p.Disabled(true);
            Check(!p.Open("ignored",true,true));
            p.Inspect();
            p.Disabled(false);
            Check(!p.Open("fail",false,true));
            p.Inspect();
            Check(p.Open("final",false,false));
        }
        std::puts("");
    }
    return 0;
}
} // namespace scenemovie